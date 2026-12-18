#pragma once
#ifndef RANKDIALOGBASE_H
#define RANKDIALOGBASE_H

#include <QDateTime>
#include <QDialog>
#include <QList>
#include <QString>

class QTableWidget;
class QPushButton;

struct RankDialogEntry
{
    QString nickname;
    int seconds = 0;
    QDateTime dateTime;
};

// 排行榜对话框公共基类：统一表格、清空、导出与前三名高亮逻辑。
// 派生类只需提供数据源、导出/清空实现及对应文案。
class RankDialogBase : public QDialog
{
public:
    explicit RankDialogBase(QWidget* parent = nullptr);

protected:
    // 由派生类构造函数调用，完成界面搭建
    void buildUi(const QString& title, const QString& timeHeader);

    virtual QList<RankDialogEntry> loadEntries() const = 0;
    virtual bool exportRecords(const QString& filePath) const = 0;
    virtual void clearRecords() = 0;
    virtual QString clearQuestion() const = 0;
    virtual QString clearDoneText() const = 0;
    virtual QString exportDialogTitle() const = 0;
    virtual QString defaultExportFileName() const = 0;

private:
    void refreshTable();

    QTableWidget* m_table = nullptr;
    QPushButton* m_btnExport = nullptr;
    QPushButton* m_btnClear = nullptr;
    QPushButton* m_btnClose = nullptr;
};

#endif
