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

// Map a point in widget coordinates to snapshot coordinates.
QPointF focusToSnapshot(const QPointF &widgetFocus, const QSizeF &widgetSize, const QSizeF &snapSize);

// Map a point in widget coordinates to snapshot coordinates given the currently visible rect.
QPointF widgetToSnapshot(const QPointF &widgetPos, const QSizeF &widgetSize, const QRectF &visibleSnapRect);

// Compute a floating magnifier lens rect inside `screenBounds` that avoids overlapping
// the captured source region around `cursor`.
QRectF lensRect(const QRectF &screenBounds, const QPointF &cursor, const QSizeF &lensSize, double scale);

// Normalize and clamp a drag-selection rectangle to `bounds`.
QRectF normalizedSelection(const QPointF &a, const QPointF &b, const QSizeF &bounds);

} // namespace ZoomMath
