#include "LiveZoomOverlay.h"
#include "ZoomMath.h"

#include <QCursor>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

#include <algorithm>
#include <cmath>

LiveZoomOverlay::LiveZoomOverlay(QWidget *parent)
    : QWidget(parent,
              Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::BypassWindowManagerHint
                  | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_ShowWithoutActivating);
    resize(m_lensSize);

    connect(&m_timer, &QTimer::timeout, this, &LiveZoomOverlay::refreshCapture);
    m_timer.start(33); // ~30 fps
    refreshCapture();
}

void LiveZoomOverlay::adjustScale(bool zoomIn)
{
    m_scale = ZoomMath::stepScale(m_scale, zoomIn);
    refreshCapture();
}

void LiveZoomOverlay::refreshCapture()
{
    const QPoint cursor = QCursor::pos();
    QScreen *screen = QGuiApplication::screenAt(cursor);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen) {
        return;
    }

    const QRect screenGeom = screen->geometry();
    const QRectF lens = ZoomMath::lensRect(screenGeom, cursor, m_lensSize, m_scale);
    setGeometry(lens.toRect());

    const int srcW = std::max(1, static_cast<int>(std::round(m_lensSize.width() / m_scale)));
    const int srcH = std::max(1, static_cast<int>(std::round(m_lensSize.height() / m_scale)));
    const int maxX = std::max(screenGeom.left(), screenGeom.right() - srcW + 1);
    const int maxY = std::max(screenGeom.top(), screenGeom.bottom() - srcH + 1);
    const int srcX = std::clamp(cursor.x() - srcW / 2, screenGeom.left(), maxX);
    const int srcY = std::clamp(cursor.y() - srcH / 2, screenGeom.top(), maxY);

    // grabWindow(0, x, y, w, h) takes coordinates relative to the screen.
    m_frame = screen->grabWindow(0, srcX - screenGeom.x(), srcY - screenGeom.y(), srcW, srcH);
    update();
}

void LiveZoomOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (!m_frame.isNull()) {
        p.drawPixmap(rect(), m_frame);
    } else {
        p.fillRect(rect(), Qt::black);
    }

    // Crisp border + zoom badge.
    p.setPen(QPen(QColor(0x00, 0x7A, 0xFF), 2));
    p.drawRect(rect().adjusted(1, 1, -1, -1));

    const QString badge = QString::number(m_scale, 'f', 1) + QLatin1Char('x');
    const QRect badgeRect(8, 8, 48, 22);
    p.fillRect(badgeRect, QColor(0, 0, 0, 170));
    p.setPen(Qt::white);
    p.drawText(badgeRect, Qt::AlignCenter, badge);
}
