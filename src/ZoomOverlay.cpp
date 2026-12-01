#include "ZoomOverlay.h"
#include "ZoomMath.h"

#include <QCursor>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

ZoomOverlay::ZoomOverlay(const QPixmap &snapshot, QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
    , m_snapshot(snapshot)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setMouseTracking(true);
    setCursor(Qt::BlankCursor);
    m_focus = mapFromGlobal(QCursor::pos());
}

void ZoomOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Map widget coords to snapshot pixels, then take the visible window.
    const QSizeF snapSize = m_snapshot.size();
    const QSizeF widgetSize = size();
    const QPointF focusInSnap(m_focus.x() * snapSize.width() / widgetSize.width(),
                              m_focus.y() * snapSize.height() / widgetSize.height());

    const QRectF src = ZoomMath::visibleRect(snapSize, m_scale, focusInSnap);
    p.drawPixmap(rect(), m_snapshot, src);
}

void ZoomOverlay::mouseMoveEvent(QMouseEvent *event)
{
    m_focus = event->position();
    update();
}

void ZoomOverlay::mousePressEvent(QMouseEvent *)
{
    // Right click exits, matching ZoomIt's behavior.
    exitOverlay();
}

void ZoomOverlay::wheelEvent(QWheelEvent *event)
{
    const bool zoomIn = event->angleDelta().y() > 0;
    m_scale = ZoomMath::stepScale(m_scale, zoomIn);
    update();
    event->accept();
}

void ZoomOverlay::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        exitOverlay();
        break;
    case Qt::Key_Up:
        m_scale = ZoomMath::stepScale(m_scale, true);
        update();
        break;
    case Qt::Key_Down:
        m_scale = ZoomMath::stepScale(m_scale, false);
        update();
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void ZoomOverlay::exitOverlay()
{
    emit finished();
    close();
}
