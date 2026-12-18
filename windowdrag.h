#pragma once
#ifndef WINDOWDRAG_H
#define WINDOWDRAG_H

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QComboBox>
#include <QEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QObject>
#include <QPlainTextEdit>
#include <QPoint>
#include <QSpinBox>
#include <QTextEdit>
#include <QWidget>
#include <QWindow>

// 仅允许从窗口顶栏拖动的无边框窗口事件过滤器
class WindowTopBarDragFilter : public QObject
{
public:
    explicit WindowTopBarDragFilter(QWidget* window, QObject* parent = nullptr)
        : QObject(parent), m_window(window)
    {
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (!m_window) return false;

        switch (event->type()) {
        case QEvent::MouseButtonPress: {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton && !isInteractiveWidget(watched)) {
                // 优先使用系统原生拖动，避免无边框窗口手动 move 造成的闪烁/跳变/残影
                if (QWindow* wh = m_window->windowHandle()) {
                    if (wh->startSystemMove()) {
                        m_dragging = false;
                        return true;
                    }
                }
                m_dragging = true;
                m_dragPos = me->globalPosition().toPoint() - m_window->pos();
                return true;
            }
            return false;
        }
        case QEvent::MouseMove: {
            auto* me = static_cast<QMouseEvent*>(event);
            if (m_dragging && (me->buttons() & Qt::LeftButton)) {
                m_window->move(me->globalPosition().toPoint() - m_dragPos);
                return true;
            }
            break;
        }
        case QEvent::MouseButtonRelease:
            if (m_dragging) {
                m_dragging = false;
                return true;
            }
            break;
        default:
            break;
        }
        return false;
    }

private:
    static bool isInteractiveWidget(QObject* obj)
    {
        auto* w = qobject_cast<QWidget*>(obj);
        if (!w) return false;
        return qobject_cast<QAbstractButton*>(w)
            || qobject_cast<QAbstractSlider*>(w)
            || qobject_cast<QComboBox*>(w)
            || qobject_cast<QSpinBox*>(w)
            || qobject_cast<QLineEdit*>(w)
            || qobject_cast<QTextEdit*>(w)
            || qobject_cast<QPlainTextEdit*>(w);
    }

    QWidget* m_window = nullptr;
    bool m_dragging = false;
    QPoint m_dragPos;
};

// 为顶栏及其子控件安装拖动过滤器（按钮等交互控件保持原有事件行为）
inline void installTopBarDrag(QWidget* topBar, QWidget* window)
{
    if (!topBar || !window) return;
    auto* filter = new WindowTopBarDragFilter(window, topBar);
    topBar->installEventFilter(filter);
    const auto children = topBar->findChildren<QWidget*>();
    for (QWidget* child : children) {
        if (child && !child->isWindow())
            child->installEventFilter(filter);
    }
}

#endif
