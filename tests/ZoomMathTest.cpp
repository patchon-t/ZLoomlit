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

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
