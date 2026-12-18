#include "helpdialog.h"
#include "thememanager.h"
#include "uistyle.h"

#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

// HelpDialog.cpp
// 这个对话框用于显示游戏的帮助信息，包含一个标题和一段说明文本，以及一个关闭按钮
HelpDialog::HelpDialog(QWidget* parent)
    : QDialog(parent),
    titleLabel(new QLabel(this)),
    contentLabel(new QLabel()),
    closeBtn(new QPushButton("我知道了", this))
{
    setFixedSize(540, 420);
    setModal(true);

    applyGlassDialogBackground(this);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    // 统一自定义顶栏
    setupGlassDialogTopBar(this, layout, "帮助", "帮助");

    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(glassTitleLabelStyle());

    contentLabel->setWordWrap(true);
    contentLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    contentLabel->setStyleSheet(glassTextLabelStyle());
    contentLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    // 帮助文本可能超过固定高度，使用透明滚动区域避免文字被裁剪或布局错位
    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setStyleSheet(R"(
        QScrollArea {
            background: transparent;
            border: none;
        }
        QScrollArea > QWidget > QWidget {
            background: transparent;
        }
        QScrollBar:vertical {
            background: rgba(255, 255, 255, 0.10);
            width: 10px;
            margin: 4px 2px 4px 0;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: rgba(0, 0, 0, 0.30);
            min-height: 24px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(0, 0, 0, 0.45);
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
            background: transparent;
        }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
        }
    )");
    scroll->viewport()->setStyleSheet("background: transparent;");
    scroll->setWidget(contentLabel);

    closeBtn->setFixedHeight(40);
    closeBtn->setMinimumWidth(140);
    closeBtn->setStyleSheet(glassButtonStyle(QColor(0, 145, 255)));
    applyGlassShadow(closeBtn, QColor(0, 0, 0, 85));

    layout->addWidget(titleLabel);
    layout->addWidget(scroll, 1);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);

    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

// 设置帮助对话框的标题文本
void HelpDialog::setHelpTitle(const QString& title)
{
    titleLabel->setText(title);
}

// 设置帮助对话框的内容文本
void HelpDialog::setHelpText(const QString& text)
{
    contentLabel->setText(text);
}
