#include "timedwindow.h"
#include "helpdialog.h"
#include "resultdialog.h"
#include "uistyle.h"
#include "thememanager.h"
#include "rankmanager.h"
#include "glassmessagebox.h"

#include <QInputDialog>
#include <QPushButton>
#include <QCloseEvent>
#include <QMessageBox>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSettings>

// 倒计时刷新间隔（毫秒）：基于经过时间计算剩余秒数，刷新间隔只影响显示精度
static constexpr int kTimingTickMs = 200;

// 将剩余时间格式化为 mm:ss 形式
QString TimedWindow::formatTime(int sec) const
{
    if (sec < 0) sec = 0;
    int min = sec / 60;
    int s = sec % 60;
    return QString("%1:%2")
        .arg(min, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

// 构造函数，设置窗口标题、加载总时间配置、初始化游戏状态、创建 UI 元素和连接信号槽
TimedWindow::TimedWindow(QWidget* parent, bool autoStart) : GameWindow(parent)
{
    setWindowTitle("计时模式");
    setModeTitle("计时模式");

    QSettings s;
    totalSec = s.value("game/timedModeTotalSec", 600).toInt();
    if (totalSec < 60) totalSec = 60;
    if (totalSec > 3600) totalSec = 3600;

    leftSec = totalSec;
    removedPairs = 0;
    gameFinished = false;
    isPaused = false;

    setupCommonModeButtons(QColor(255, 146, 48), true, QSize(115, 42));

    labTime = new QLabel(this);
    labTime->setMinimumWidth(220);
    labTime->setFixedHeight(42);
    labTime->setAlignment(Qt::AlignCenter);
    labTime->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    labTime->setStyleSheet(glassTimeLabelStyle());
    labTime->setText(QString("剩余 %1 / 总计 %2")
        .arg(formatTime(leftSec))
        .arg(formatTime(totalSec)));

    QVBoxLayout* mainLayout = qobject_cast<QVBoxLayout*>(layout());
    if (mainLayout) {
        mainLayout->insertWidget(1, labTime, 0, Qt::AlignCenter);
    }

    btnLayout->addSpacing(20);

    pauseMask = new QWidget(boardWidget);
    pauseMask->setStyleSheet(R"(
    QWidget {
        background-color: rgba(160, 160, 160, 0.20);
        border: 1px solid rgba(255, 255, 255, 0.30);
        border-radius: 18px; 
    }
)");
    pauseMask->hide();

    pauseLabel = new QLabel("已暂停", pauseMask);
    pauseLabel->setAlignment(Qt::AlignCenter);
    pauseLabel->setStyleSheet(R"(
    QLabel{
        color: rgba(255,255,255,0.98);
        font-size: 46px;
        font-weight: 800;
        background: transparent;
        border: none; 
    }
)");

    pauseSubLabel = new QLabel("点击「继续」恢复游戏", pauseMask);
    pauseSubLabel->setAlignment(Qt::AlignCenter);
    pauseSubLabel->setStyleSheet(R"(
    QLabel{
        color: rgba(255,255,255,0.92);
        font-size: 16px;
        font-weight: 600;
        background: transparent;
        border: none;
    }
)");

    disconnect(btnBack, nullptr, nullptr, nullptr);
    connect(btnBack, &QPushButton::clicked, this, [this]() {
        if (m_forceClosing || gameFinished) {
            stopTiming();
            backToMain();
            return;
        }

        pauseForModalDialog();
        const bool ok = GlassMessageBox::question(this, "提示", "你真的要退出吗？退出后将返回主菜单，不保存当前进度。");
        resumeAfterModalDialog();
        if (!ok) return;

        stopTiming();
        backToMain();
        });

    connect(btnPause, &QPushButton::clicked, this, [this]() {
        if (gameFinished) return;
        setPaused(!isPaused);
        });

    timer = new QTimer(this);
    timer->setTimerType(Qt::PreciseTimer);
    connect(timer, &QTimer::timeout, this, &TimedWindow::onTimerTimeout);

    if (autoStart) {
        initGame();
        startGame();
    }
}

// 初始化游戏状态，设置棋盘大小、计时器、分数等
void TimedWindow::initGame()
{
    m_control->setMaxType(ThemeManager::instance().tileTypeCount());
    m_control->initMap(8, 12);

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
}

// 创建棋盘并开始计时
void TimedWindow::startGame()
{
    createBoard();
    refreshBoard();
    startTiming();
}

// 开始/停止计时（仅累计真实经过时间，暂停或弹窗期间不计时）
void TimedWindow::startTiming()
{
    if (gameFinished || isPaused) return;
    if (!m_clock.isValid()) m_clock.start();
    if (timer && !timer->isActive()) timer->start(kTimingTickMs);
}

void TimedWindow::stopTiming()
{
    if (m_clock.isValid()) {
        m_elapsedMs += m_clock.elapsed();
        m_clock.invalidate();
    }
    if (timer) timer->stop();
}

// 根据真实经过时间计算剩余秒数
int TimedWindow::computeLeftSec() const
{
    qint64 elapsed = m_elapsedMs;
    if (m_clock.isValid()) elapsed += m_clock.elapsed();

    const qint64 totalMs = static_cast<qint64>(totalSec) * 1000;
    if (elapsed >= totalMs) return 0;
    return totalSec - static_cast<int>(elapsed / 1000);
}

// 刷新剩余时间标签
void TimedWindow::updateTimeLabel()
{
    if (!labTime) return;
    labTime->setText(QString("剩余 %1 / 总计 %2")
        .arg(formatTime(leftSec))
        .arg(formatTime(totalSec)));
}

// 弹窗期间冻结计时，关闭弹窗后恢复
void TimedWindow::pauseForModalDialog()
{
    if (isPaused || gameFinished) return;
    stopTiming();
}

void TimedWindow::resumeAfterModalDialog()
{
    if (isPaused || gameFinished) return;
    startTiming();
}

// 按实际经过时间刷新剩余时间，时间耗尽时结束游戏
void TimedWindow::onTimerTimeout()
{
    if (gameFinished || isPaused) return;

    const int newLeft = computeLeftSec();
    if (newLeft == leftSec) return;

    leftSec = newLeft;
    updateTimeLabel();

    if (leftSec <= 0) {
        finishTimedGame(false);
    }
}

// 每消除一对，增加 removedPairs 计数；如果棋盘已空，结束游戏
void TimedWindow::onPairRemoved()
{
    if (gameFinished) return;
    removedPairs++;
    if (m_control->isEmpty()) {
        onGameCleared();
    }
}

// 结束游戏，显示结果对话框；如果赢了且是计时模式本体，允许输入昵称并记录成绩
void TimedWindow::finishTimedGame(bool win)
{
    if (gameFinished) return;
    gameFinished = true;

    leftSec = win ? computeLeftSec() : 0;
    stopTiming();
    m_control->setInputEnabled(false);
    if (btnPause) btnPause->setEnabled(false);
    if (btnReset) btnReset->setEnabled(false);
    if (btnHint) btnHint->setEnabled(false);
    updateTimeLabel();

    // 仅“计时模式本体”写入排行榜；关卡模式(LevelWindow)通过 shouldRecordRank() 排除
    if (win && shouldRecordRank()) {
        bool ok = false;
        QString nickname = QInputDialog::getText(
            this,
            "记录成绩",
            "请输入昵称：",
            QLineEdit::Normal,
            "",
            &ok
        );

        if (ok) {
            RankManager::instance().addRecord(nickname, leftSec);
        }
    }

    ResultDialog dlg(this);
    dlg.setResult(win, totalSec, leftSec, removedPairs);
    dlg.exec();
    backToMain();
}

// 游戏获胜时调用，结束游戏并显示结果
void TimedWindow::onGameCleared()
{
    finishTimedGame(true);
}

// 暂停或恢复游戏，更新界面状态和计时器
void TimedWindow::setPaused(bool paused)
{
    if (gameFinished) return;

    isPaused = paused;
    m_control->setInputEnabled(!paused);
    if (btnReset) btnReset->setEnabled(!paused);
    if (btnHint) btnHint->setEnabled(!paused);

    if (paused) {
        stopTiming();
        updatePauseMaskGeometry();
        if (pauseMask) {
            pauseMask->show();
            pauseMask->raise();
        }
        if (btnPause) btnPause->setText("继续");
    }
    else {
        if (pauseMask) pauseMask->hide();
        startTiming();
        if (btnPause) btnPause->setText("暂停");
    }
}

// 更新暂停遮罩的位置和大小，使其覆盖棋盘，并调整标签位置
void TimedWindow::updatePauseMaskGeometry()
{
    if (!pauseMask || !boardWidget) return;
    pauseMask->setGeometry(boardWidget->rect());

    const QRect r = pauseMask->rect();
    if (pauseLabel)    pauseLabel->setGeometry(0, r.height() / 2 - 58, r.width(), 58);
    if (pauseSubLabel) pauseSubLabel->setGeometry(0, r.height() / 2 + 6, r.width(), 28);
}

// 窗口大小改变时，更新暂停遮罩的几何形状以适应新的棋盘大小
void TimedWindow::resizeEvent(QResizeEvent* event)
{
    GameWindow::resizeEvent(event);
    updatePauseMaskGeometry();
}

QString TimedWindow::helpTitle() const
{
    return "计时模式帮助";
}

QString TimedWindow::helpText() const
{
    return
        "计时模式说明：\n"
        "1. 在倒计时结束前尽可能完成消除。\n"
        "2. 连线最多 2 拐点，可绕棋盘外侧。\n"
        "3. 合理使用“提示”和“重排”提高效率。";
}

void TimedWindow::closeEvent(QCloseEvent* event)
{
    if (m_forceClosing || gameFinished) {
        stopTiming();
        event->accept();
        return;
    }

    pauseForModalDialog();
    const bool ok = GlassMessageBox::question(this, "提示", "你真的要退出吗？退出后将返回主菜单，不保存当前进度。");
    resumeAfterModalDialog();
    if (!ok) {
        event->ignore();
        return;
    }

    event->ignore();
    QTimer::singleShot(0, this, [this]() {
        stopTiming();
        backToMain();
        });
}