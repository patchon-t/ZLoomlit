#include "ZoomMath.h"

#include <cmath>
#include <cstdio>

static int failures = 0;

static void check(bool ok, const char *what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

static bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }

int main()
{
    check(near(ZoomMath::clampScale(0.5), ZoomMath::kMinScale), "clamp below min");
    check(near(ZoomMath::clampScale(99), ZoomMath::kMaxScale), "clamp above max");

    check(near(ZoomMath::stepScale(2.0, true), 2.0 * ZoomMath::kWheelStep), "zoom in multiplies");
    check(near(ZoomMath::stepScale(1.0, false), ZoomMath::kMinScale), "zoom out never below min");

    const QSizeF src(1920, 1080);

    QRectF r = ZoomMath::visibleRect(src, 2.0, QPointF(960, 540));
    check(near(r.width(), 960) && near(r.height(), 540), "2x shows half the size");
    check(near(r.center().x(), 960) && near(r.center().y(), 540), "centered on focus");

    r = ZoomMath::visibleRect(src, 2.0, QPointF(0, 0));
    check(near(r.x(), 0) && near(r.y(), 0), "clamped at top-left corner");

    r = ZoomMath::visibleRect(src, 2.0, QPointF(1920, 1080));
    check(near(r.right(), 1920) && near(r.bottom(), 1080), "clamped at bottom-right corner");

    r = ZoomMath::visibleRect(src, 1.0, QPointF(100, 100));
    check(near(r.width(), 1920) && near(r.height(), 1080), "1x shows whole image");

    const QPointF snapFocus = ZoomMath::focusToSnapshot(QPointF(480, 270), QSizeF(960, 540), src);
    check(near(snapFocus.x(), 960) && near(snapFocus.y(), 540), "focusToSnapshot scales widget to snapshot");

    const QRectF vis(480, 270, 960, 540);
    const QPointF mapped = ZoomMath::widgetToSnapshot(QPointF(480, 270), QSizeF(960, 540), vis);
    check(near(mapped.x(), 960) && near(mapped.y(), 540), "widgetToSnapshot maps into visible rect");

    const QPointF zeroSafe = ZoomMath::widgetToSnapshot(QPointF(10, 10), QSizeF(0, 0), vis);
    check(near(zeroSafe.x(), vis.left()) && near(zeroSafe.y(), vis.top()), "widgetToSnapshot guards zero widget size");

    const QRectF screen(0, 0, 1920, 1080);
    const QRectF lens1 = ZoomMath::lensRect(screen, QPointF(200, 500), QSizeF(420, 280), 2.0);
    check(lens1.left() > 200 + 105, "lens placed to right of source rect");
    check(screen.contains(lens1), "lens stays inside screen");

    const QRectF lens2 = ZoomMath::lensRect(screen, QPointF(1850, 500), QSizeF(420, 280), 2.0);
    check(lens2.right() < 1850 - 105, "lens flips to left near right edge");
    check(screen.contains(lens2), "flipped lens stays inside screen");

    const QRectF sel = ZoomMath::normalizedSelection(QPointF(500, 400), QPointF(-20, 100), src);
    check(near(sel.x(), 0) && near(sel.y(), 100) && near(sel.right(), 500) && near(sel.bottom(), 400),
          "normalizedSelection normalizes and clamps to bounds");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
