#include "rankmanager.h"
#include "rankutil.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTextStream>
#include <algorithm>

namespace {
constexpr int kMaxRankSeconds = 24 * 3600;
}

/// 排行榜管理器实现
RankManager& RankManager::instance()
{
    static RankManager ins;
    return ins;
}

/// 获取排行榜数据存储路径
QString RankManager::storagePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/timed_rank.json";
}

/// 加载排行榜数据
void RankManager::load()
{
    m_records.clear();

    const QString path = storagePath();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return;

    const QByteArray data = f.readAll();
    f.close();

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        // 数据损坏时备份原文件，避免后续保存覆盖导致原始成绩丢失
        const QString bakPath = path + ".bak";
        QFile::remove(bakPath);
        QFile::rename(path, bakPath);
        return;
    }

    const QJsonArray arr = doc.array();
    for (const auto& v : arr) {
        if (!v.isObject()) continue;
        QJsonObject o = v.toObject();

        RankRecord rec;
        rec.nickname = rankNormalizeNickname(o.value("nickname").toString(QStringLiteral("Anonymous")));
        rec.leftSec = qBound(0, o.value("leftSec").toInt(0), kMaxRankSeconds);
        rec.dateTime = QDateTime::fromString(o.value("dateTime").toString(), Qt::ISODate);

        if (!rec.dateTime.isValid())
            rec.dateTime = QDateTime::currentDateTime();

        m_records.push_back(rec);
    }

    sortAndTrim();
}

// 保存排行榜数据（通过 QSaveFile 原子写入，避免写入中断损坏文件）
void RankManager::save()
{
    sortAndTrim();

    QJsonArray arr;
    for (const auto& rec : m_records) {
        QJsonObject o;
        o["nickname"] = rec.nickname;
        o["leftSec"] = rec.leftSec;
        o["dateTime"] = rec.dateTime.toString(Qt::ISODate);
        arr.push_back(o);
    }

    QSaveFile f(storagePath());
    if (!f.open(QIODevice::WriteOnly))
        return;

    f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    f.commit();
}

// 添加排行榜记录
void RankManager::addRecord(const QString& nickname, int leftSec)
{
    RankRecord rec;
    rec.nickname = rankNormalizeNickname(nickname);
    rec.leftSec = qBound(0, leftSec, kMaxRankSeconds);
    rec.dateTime = QDateTime::currentDateTime();

    m_records.push_back(rec);
    sortAndTrim();
    save();
}

// 获取排行榜前N条记录
QList<RankRecord> RankManager::topRecords(int limit) const
{
    QList<RankRecord> out = m_records;
    if (limit > 0 && out.size() > limit)
        out = out.mid(0, limit);
    return out;
}

// 清空排行榜数据
void RankManager::clear()
{
    m_records.clear();
    save();
}

// 排序并裁剪排行榜数据，保持最多10条记录
void RankManager::sortAndTrim()
{
    std::sort(m_records.begin(), m_records.end(), [](const RankRecord& a, const RankRecord& b) {
        if (a.leftSec != b.leftSec)
            return a.leftSec > b.leftSec; // 剩余时间越多越靠前
        return a.dateTime < b.dateTime;   // 时间早的靠前
        });

    while (m_records.size() > 10)
        m_records.removeLast();
}

// 导出排行榜数据到 CSV 文件，返回是否成功
bool RankManager::exportToCsv(const QString& filePath) const
{
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;

    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << QChar(0xFEFF); // UTF-8 BOM，避免 Excel 直接打开中文乱码
    out << "nickname,leftSec,dateTime\n";
    for (const auto& r : m_records) {
        out << "\"" << rankCsvNickname(r.nickname) << "\","
            << r.leftSec << ","
            << r.dateTime.toString(Qt::ISODate) << "\n";
    }
    return true;
}
