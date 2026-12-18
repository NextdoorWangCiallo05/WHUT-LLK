#pragma once
#ifndef RANKDIALOG_H
#define RANKDIALOG_H

#include "rankdialogbase.h"

class RankDialog : public RankDialogBase
{
    Q_OBJECT
public:
    explicit RankDialog(QWidget* parent = nullptr);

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
