#include "levelwindow.h"
#include "thememanager.h"
#include "uistyle.h"
#include "glassmessagebox.h"

#include <QTimer>
#include <QSettings>

// 关卡模式窗口，包含三关不同大小的棋盘，通关后自动进入下一关并解锁下一关按钮
LevelWindow::LevelWindow(int startLevel, QWidget* parent)
    : TimedWindow(parent, false),
    m_level(startLevel),
    m_switchingLevel(false)
{
    if (m_level < 1) m_level = 1;
    if (m_level > 3) m_level = 3;

    setWindowTitle("关卡模式");
    setModeTitle(QString("关卡模式 - 第%1关").arg(m_level));

    const QString levelBtnStyle = glassButtonStyle(QColor(219, 52, 242));
    if (btnBack)  btnBack->setStyleSheet(levelBtnStyle);
    if (btnPause) btnPause->setStyleSheet(levelBtnStyle);
    if (btnReset) btnReset->setStyleSheet(levelBtnStyle);
    if (btnHint)  btnHint->setStyleSheet(levelBtnStyle);
    if (btnHelp)  btnHelp->setStyleSheet(levelBtnStyle);

    initGame();
    startGame();
}

// 根据当前关卡设置棋盘大小
void LevelWindow::applyLevelSize()
{
    if (m_level == 1) {
        m_control->initMap(8, 7);
    }
    else if (m_level == 2) {
        m_control->initMap(9, 10);
    }
    else {
        m_control->initMap(10, 13);
    }
}

// 初始化游戏状态，设置棋盘大小，重置计时器和相关变量
void LevelWindow::initGame()
{
    m_control->setMaxType(ThemeManager::instance().tileTypeCount());
    applyLevelSize();

    leftSec = totalSec;
    m_elapsedMs = 0;
    m_clock.invalidate();
    removedPairs = 0;
    gameFinished = false;
    isPaused = false;
    m_control->setInputEnabled(true);

    updateTimeLabel();

    if (btnPause) {
        btnPause->setText("暂停");
        btnPause->setEnabled(true);
    }
    if (btnReset) btnReset->setEnabled(true);
    if (btnHint) btnHint->setEnabled(true);
    if (pauseMask) pauseMask->hide();

    m_switchingLevel = false;
}

// 刷新关卡模式的剩余时间标签（保留当前关卡号）
void LevelWindow::updateTimeLabel()
{
    if (!labTime) return;
    labTime->setText(QString("第%1关  剩余 %2 / 总计 %3")
        .arg(m_level)
        .arg(formatTime(leftSec))
        .arg(formatTime(totalSec)));
}

// 关卡通关处理，解锁下一关按钮，自动进入下一关，显示过关提示
void LevelWindow::onGameCleared()
{
    if (m_switchingLevel) return;
    m_switchingLevel = true;

    {
        QSettings s;
        int unlockedMax = qBound(1, s.value("level/unlockedMax", 1).toInt(), 3);
        if (m_level >= unlockedMax && m_level < 3) {
            s.setValue("level/unlockedMax", m_level + 1);
        }
    }

    if (m_level >= 3) {
        finishTimedGame(true);
        return;
    }

    m_control->setInputEnabled(false);
    isPaused = true;
    gameFinished = true;
    stopTiming();

    ++m_level;

    QTimer::singleShot(0, this, [this]() {
        setModeTitle(QString("关卡模式 - 第%1关").arg(m_level));

        initGame();
        createBoard();
        refreshBoard();

        GlassMessageBox::information(this, "过关", QString("恭喜通过，进入第%1关！").arg(m_level));

        // 过关提示关闭后再开始下一关计时
        startTiming();
        });
}

QString LevelWindow::helpTitle() const
{
    return "关卡模式帮助";
}

QString LevelWindow::helpText() const
{
    return
        "关卡模式说明：\n"
        "1. 共三关，棋盘依次为 8×7、9×10、10×13。\n"
        "2. 每关倒计时使用设置中的计时模式时长。\n"
        "3. 通关当前关卡后自动进入下一关，并解锁下一关按钮。\n"
        "4. 任意关卡时间耗尽则挑战失败。";
}