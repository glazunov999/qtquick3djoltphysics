#include "mousehandler.h"

#include <QCursor>
#include <QDebug>

MouseHandler::MouseHandler(QObject *parent) : QObject(parent)
{
}

void MouseHandler::grabMouse(QQuickWindow *window)
{
    window->setMouseGrabEnabled(true);
    QGuiApplication::setOverrideCursor(QCursor(Qt::BlankCursor));
    m_window = window;
    m_lastMousePos = QCursor::pos();
    m_grabMousePos = m_lastMousePos;
}

void MouseHandler::releaseMouse(QQuickWindow *window)
{
    window->setMouseGrabEnabled(false);
    QGuiApplication::restoreOverrideCursor();
    m_window = nullptr;
    QCursor::setPos(m_grabMousePos.toPoint());
}

QPointF MouseHandler::getMouseDelta()
{
    const auto pos = QCursor::pos();
    const auto delta = m_lastMousePos - pos;

    m_lastMousePos = pos;

    if (!m_window)
        return delta;

    const QPointF middle(m_window->width() / 2.0, m_window->height() / 2.0);
    const QPoint center = m_window->mapToGlobal(middle).toPoint();
    if (pos == center)
        return delta;

    m_lastMousePos = center;
    QCursor::setPos(center);
    return delta;
}
