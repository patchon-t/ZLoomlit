#pragma once

#include <QPointF>
#include <QRectF>
#include <QSizeF>

// Pure geometry for the zoom viewport. No Qt widgets, so it is unit-testable.
namespace ZoomMath {

constexpr double kMinScale = 1.0;
constexpr double kMaxScale = 16.0;
constexpr double kWheelStep = 1.25;

double clampScale(double scale);

// Scale after one wheel notch / one zoom-key press. zoomIn=true multiplies.
double stepScale(double scale, bool zoomIn);

// The part of a source image of size `source` that is visible at `scale`,
// centered on `focus` and clamped so it never leaves the image.
QRectF visibleRect(const QSizeF &source, double scale, const QPointF &focus);

} // namespace ZoomMath
