#pragma once
#ifndef TIMEDWINDOW_H
#define TIMEDWINDOW_H

#include "gamewindow.h"
#include <QElapsedTimer>
#include <QTimer>
#include <QLabel>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QResizeEvent>
#include <QCloseEvent>

class TimedWindow : public GameWindow
{
    Q_OBJECT
public:
    explicit TimedWindow(QWidget* parent = nullptr, bool autoStart = true);

protected:
    void initGame() override;
    void startGame() override;

    QString helpTitle() const override;
    QString helpText() const override;

    void resizeEvent(QResizeEvent* event) override;
    void closeEvent(QCloseEvent* event) override; // 自己管关闭

    QString formatTime(int sec) const;
    void finishTimedGame(bool win);
    void setPaused(bool paused);
    void updatePauseMaskGeometry();

    // 基于真实经过时间的计时控制，避免定时器自减漂移
    void startTiming();
    void stopTiming();
    int computeLeftSec() const;
    virtual void updateTimeLabel();
    virtual bool shouldRecordRank() const { return true; }

    void pauseForModalDialog() override;
    void resumeAfterModalDialog() override;

    QTimer* timer = nullptr;
    QElapsedTimer m_clock;
    qint64 m_elapsedMs = 0;
    QLabel* labTime = nullptr;
    QLabel* pauseSubLabel = nullptr;

    int leftSec = 0;
    int totalSec = 0;
    int removedPairs = 0;

    QWidget* pauseMask = nullptr;
    QLabel* pauseLabel = nullptr;

    bool isPaused = false;
    bool gameFinished = false;

    void onGameCleared() override;
    void onPairRemoved() override;

private slots:
    void onTimerTimeout();
};

#endif