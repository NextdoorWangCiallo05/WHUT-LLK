#pragma once
#ifndef HELPDIALOG_H
#define HELPDIALOG_H

#include <QDialog>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

class QLabel;
class QPushButton;

class HelpDialog : public QDialog
{
    Q_OBJECT
public:
    explicit HelpDialog(QWidget* parent = nullptr);

    void setHelpTitle(const QString& title);
    void setHelpText(const QString& text);

private:
    QLabel* titleLabel;
    QLabel* contentLabel;
    QPushButton* closeBtn;
};

#endif