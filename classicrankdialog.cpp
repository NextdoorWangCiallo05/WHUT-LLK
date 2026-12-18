#include "classicrankdialog.h"
#include "classicrankmanager.h"

ClassicRankDialog::ClassicRankDialog(QWidget* parent)
    : RankDialogBase(parent)
{
    buildUi("经典模式排行榜（用时越短越好）", "用时");
}

QList<RankDialogEntry> ClassicRankDialog::loadEntries() const
{
    ClassicRankManager::instance().load();
    const QList<ClassicRankRecord> records = ClassicRankManager::instance().topRecords(10);

    QList<RankDialogEntry> out;
    out.reserve(records.size());
    for (const ClassicRankRecord& r : records) {
        RankDialogEntry e;
        e.nickname = r.nickname;
        e.seconds = r.usedSec;
        e.dateTime = r.dateTime;
        out.push_back(e);
    }
    return out;
}

bool ClassicRankDialog::exportRecords(const QString& filePath) const
{
    ClassicRankManager::instance().load();
    return ClassicRankManager::instance().exportToCsv(filePath);
}

void ClassicRankDialog::clearRecords()
{
    ClassicRankManager::instance().clear();
}

QString ClassicRankDialog::clearQuestion() const
{
    return "确定要清空经典排行榜吗？";
}

QString ClassicRankDialog::clearDoneText() const
{
    return "经典排行榜已清空。";
}

QString ClassicRankDialog::exportDialogTitle() const
{
    return "导出经典排行榜";
}

QString ClassicRankDialog::defaultExportFileName() const
{
    return "classic_rank.csv";
}
