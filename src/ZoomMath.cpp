#include "ZoomMath.h"

#include <algorithm>
#include <cmath>

namespace ZoomMath {

double clampScale(double scale)
{
    return std::clamp(scale, kMinScale, kMaxScale);
}

double stepScale(double scale, bool zoomIn)
{
    return clampScale(zoomIn ? scale * kWheelStep : scale / kWheelStep);
}

QRectF visibleRect(const QSizeF &source, double scale, const QPointF &focus)
{
    const double s = clampScale(scale);
    const double w = source.width() / s;
    const double h = source.height() / s;

    // Center on focus, then clamp so the rect stays inside the source image.
    double x = focus.x() - w / 2.0;
    double y = focus.y() - h / 2.0;
    x = std::clamp(x, 0.0, std::max(0.0, source.width() - w));
    y = std::clamp(y, 0.0, std::max(0.0, source.height() - h));
    return QRectF(x, y, w, h);
}

QPointF focusToSnapshot(const QPointF &widgetFocus, const QSizeF &widgetSize, const QSizeF &snapSize)
{
    if (widgetSize.width() <= 0.0 || widgetSize.height() <= 0.0) {
        return QPointF(0.0, 0.0);
    }
    return QPointF(widgetFocus.x() * snapSize.width() / widgetSize.width(),
                   widgetFocus.y() * snapSize.height() / widgetSize.height());
}

QPointF widgetToSnapshot(const QPointF &widgetPos, const QSizeF &widgetSize, const QRectF &visibleSnapRect)
{
    if (widgetSize.width() <= 0.0 || widgetSize.height() <= 0.0) {
        return visibleSnapRect.topLeft();
    }
    return QPointF(visibleSnapRect.left() + (widgetPos.x() / widgetSize.width()) * visibleSnapRect.width(),
                   visibleSnapRect.top() + (widgetPos.y() / widgetSize.height()) * visibleSnapRect.height());
}

QRectF lensRect(const QRectF &screenBounds, const QPointF &cursor, const QSizeF &lensSize, double scale)
{
    const double s = clampScale(scale);
    const double halfSrcW = (lensSize.width() / s) / 2.0;
    constexpr double kMargin = 16.0;

    double x = cursor.x() + halfSrcW + kMargin;
    if (x + lensSize.width() > screenBounds.right()) {
        x = cursor.x() - halfSrcW - kMargin - lensSize.width();
    }
    double y = cursor.y() - lensSize.height() / 2.0;

    const double maxX = std::max(screenBounds.left(), screenBounds.right() - lensSize.width());
    const double maxY = std::max(screenBounds.top(), screenBounds.bottom() - lensSize.height());
    x = std::clamp(x, screenBounds.left(), maxX);
    y = std::clamp(y, screenBounds.top(), maxY);
    return QRectF(x, y, lensSize.width(), lensSize.height());
}

QRectF normalizedSelection(const QPointF &a, const QPointF &b, const QSizeF &bounds)
{
    return QRectF(a, b).normalized().intersected(QRectF(QPointF(0.0, 0.0), bounds));
}

} // namespace ZoomMath
