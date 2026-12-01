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

} // namespace ZoomMath
