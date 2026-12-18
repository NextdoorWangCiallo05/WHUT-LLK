#include "rankdialog.h"
#include "rankmanager.h"

RankDialog::RankDialog(QWidget* parent)
    : RankDialogBase(parent)
{
    buildUi("计时模式排行榜", "剩余时间");
}

QList<RankDialogEntry> RankDialog::loadEntries() const
{
    RankManager::instance().load();
    const QList<RankRecord> records = RankManager::instance().topRecords(10);

    QList<RankDialogEntry> out;
    out.reserve(records.size());
    for (const RankRecord& r : records) {
        RankDialogEntry e;
        e.nickname = r.nickname;
        e.seconds = r.leftSec;
        e.dateTime = r.dateTime;
        out.push_back(e);
    }
    return out;
}

bool RankDialog::exportRecords(const QString& filePath) const
{
    RankManager::instance().load();
    return RankManager::instance().exportToCsv(filePath);
}

void RankDialog::clearRecords()
{
    RankManager::instance().clear();
}

QString RankDialog::clearQuestion() const
{
    return "确定要清空计时排行榜吗？";
}

QString RankDialog::clearDoneText() const
{
    return "计时排行榜已清空。";
}

QString RankDialog::exportDialogTitle() const
{
    return "导出计时排行榜";
}

QString RankDialog::defaultExportFileName() const
{
    return "timed_rank.csv";
}
