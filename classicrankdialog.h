#pragma once
#ifndef CLASSICRANKDIALOG_H
#define CLASSICRANKDIALOG_H

#include "rankdialogbase.h"

class ClassicRankDialog : public RankDialogBase
{
    Q_OBJECT
public:
    explicit ClassicRankDialog(QWidget* parent = nullptr);

protected:
    QList<RankDialogEntry> loadEntries() const override;
    bool exportRecords(const QString& filePath) const override;
    void clearRecords() override;
    QString clearQuestion() const override;
    QString clearDoneText() const override;
    QString exportDialogTitle() const override;
    QString defaultExportFileName() const override;
};

#endif
