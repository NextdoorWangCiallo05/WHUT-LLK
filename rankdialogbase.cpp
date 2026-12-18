#include "rankdialogbase.h"
#include "glassmessagebox.h"
#include "uistyle.h"

#include <QFileDialog>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {
QString formatSeconds(int sec)
{
    if (sec < 0) sec = 0;
    const int m = sec / 60;
    const int s = sec % 60;
    return QString("%1:%2")
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}
}

RankDialogBase::RankDialogBase(QWidget* parent)
    : QDialog(parent)
{
    setFixedSize(560, 400);
    setModal(true);
}

void RankDialogBase::buildUi(const QString& title, const QString& timeHeader)
{
    applyGlassDialogBackground(this);

    QVBoxLayout* lay = new QVBoxLayout(this);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    setupGlassDialogTopBar(this, lay, title, title);

    QLabel* titleLabel = new QLabel(title, this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(glassTitleLabelStyle());

    QWidget* tableCard = new QWidget(this);
    tableCard->setStyleSheet(glassCardStyle());

    auto* tableShadow = new QGraphicsDropShadowEffect(tableCard);
    tableShadow->setBlurRadius(18);
    tableShadow->setOffset(0, 4);
    tableShadow->setColor(QColor(0, 0, 0, 55));
    tableCard->setGraphicsEffect(tableShadow);

    m_table = new QTableWidget(tableCard);
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({ "昵称", timeHeader, "日期" });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(true);

    m_table->setStyleSheet(R"(
        QTableWidget {
            background-color: rgba(255, 255, 255, 0.12);
            alternate-background-color: rgba(255, 255, 255, 0.08);
            color: rgba(0, 0, 0, 0.92);
            gridline-color: rgba(255, 255, 255, 0.18);
            border: 1px solid rgba(255,255,255,0.18);
            border-radius: 12px;
            font-size: 14px;
            selection-background-color: rgba(30,110,244,0.25);
            selection-color: rgba(0,0,0,0.98);
        }
        QHeaderView::section {
            background-color: rgba(255,255,255,0.18);
            color: rgba(0,0,0,0.95);
            font-weight: 700;
            border: none;
            padding: 8px;
        }
        QTableWidget::item {
            padding: 6px;
        }
    )");

    QVBoxLayout* cardLay = new QVBoxLayout(tableCard);
    cardLay->setContentsMargins(8, 8, 8, 8);
    cardLay->addWidget(m_table);

    m_btnExport = new QPushButton("导出", this);
    m_btnClear = new QPushButton("清空", this);
    m_btnClose = new QPushButton("关闭", this);

    for (auto* b : { m_btnExport, m_btnClear, m_btnClose }) {
        b->setFixedHeight(40);
        b->setMinimumWidth(110);
        applyGlassShadow(b, QColor(0, 0, 0, 85));
    }
    m_btnExport->setStyleSheet(glassButtonStyle(QColor(48, 209, 88)));
    m_btnClear->setStyleSheet(glassButtonStyle(QColor(255, 120, 70)));
    m_btnClose->setStyleSheet(glassButtonStyle(QColor(0, 145, 255)));

    QHBoxLayout* bottomRow = new QHBoxLayout();
    bottomRow->addStretch();
    bottomRow->addWidget(m_btnExport);
    bottomRow->addSpacing(10);
    bottomRow->addWidget(m_btnClear);
    bottomRow->addSpacing(10);
    bottomRow->addWidget(m_btnClose);
    bottomRow->addStretch();

    lay->addWidget(titleLabel);
    lay->addWidget(tableCard, 1);
    lay->addLayout(bottomRow);

    connect(m_btnClose, &QPushButton::clicked, this, &QDialog::accept);

    connect(m_btnClear, &QPushButton::clicked, this, [this]() {
        if (!GlassMessageBox::question(this, "确认", clearQuestion())) return;
        clearRecords();
        refreshTable();
        GlassMessageBox::information(this, "提示", clearDoneText());
        });

    connect(m_btnExport, &QPushButton::clicked, this, [this]() {
        const QString def = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
            + "/" + defaultExportFileName();
        const QString file = QFileDialog::getSaveFileName(this, exportDialogTitle(), def, "CSV 文件 (*.csv)");
        if (file.isEmpty()) return;

        if (exportRecords(file)) {
            GlassMessageBox::information(this, "提示", "导出成功。");
        }
        else {
            GlassMessageBox::warning(this, "提示", "导出失败，请检查路径权限。");
        }
        });

    refreshTable();
}

void RankDialogBase::refreshTable()
{
    const QList<RankDialogEntry> records = loadEntries();

    m_table->setRowCount(records.size());
    for (int i = 0; i < records.size(); ++i) {
        const RankDialogEntry& r = records[i];

        auto* itemName = new QTableWidgetItem(r.nickname);
        auto* itemTime = new QTableWidgetItem(formatSeconds(r.seconds));
        auto* itemDate = new QTableWidgetItem(r.dateTime.toString("yyyy-MM-dd HH:mm"));

        itemName->setTextAlignment(Qt::AlignCenter);
        itemTime->setTextAlignment(Qt::AlignCenter);
        itemDate->setTextAlignment(Qt::AlignCenter);

        if (i == 0) {
            QColor gold(212, 175, 55);
            itemName->setBackground(gold.lighter(165));
            itemTime->setBackground(gold.lighter(165));
            itemDate->setBackground(gold.lighter(165));
        }
        else if (i == 1) {
            QColor silver(192, 192, 192);
            itemName->setBackground(silver.lighter(120));
            itemTime->setBackground(silver.lighter(120));
            itemDate->setBackground(silver.lighter(120));
        }
        else if (i == 2) {
            QColor bronze(205, 127, 50);
            itemName->setBackground(bronze.lighter(130));
            itemTime->setBackground(bronze.lighter(130));
            itemDate->setBackground(bronze.lighter(130));
        }

        m_table->setItem(i, 0, itemName);
        m_table->setItem(i, 1, itemTime);
        m_table->setItem(i, 2, itemDate);
    }
}
