#include "PortalBackend.h"
#include "ScreenRecorder.h"

#include <cstdio>

static int failures = 0;

static void check(bool ok, const char *what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

int main()
{
    const QStringList args = ScreenRecorder::buildX11FfmpegArgs(
        QRect(10, 20, 1919, 1079), QStringLiteral(":1.0"), QStringLiteral("/tmp/out.mp4"), 30);
    check(args.contains(QStringLiteral("x11grab")), "ffmpeg uses x11grab");
    check(args.contains(QStringLiteral("1918x1078")), "ffmpeg rounds odd dimensions to even");
    check(args.contains(QStringLiteral(":1.0+10,20")), "ffmpeg formats display and offset");
    check(args.last() == QStringLiteral("/tmp/out.mp4"), "ffmpeg ends with output path");

    const QString defPath = ScreenRecorder::defaultOutputPath();
    check(defPath.endsWith(QStringLiteral(".mp4")) && defPath.contains(QStringLiteral("ZLoomlit_")),
          "defaultOutputPath produces mp4 filename");

    check(PortalBackend::parsePortalUri(QStringLiteral("file:///tmp/shot.png")) == QStringLiteral("/tmp/shot.png"),
          "parsePortalUri extracts local path");
    check(PortalBackend::parsePortalUri(QStringLiteral("https://example.com/a.png")).isEmpty(),
          "parsePortalUri rejects non-file URI");

    const auto shortcuts = PortalBackend::buildShortcutList({
        {QStringLiteral("static-zoom"), QStringLiteral("Static zoom"), QStringLiteral("CTRL+1")},
        {QStringLiteral("draw"), QStringLiteral("Draw"), QStringLiteral("CTRL+2")},
    });
    check(shortcuts.size() == 2, "buildShortcutList preserves count");
    check(shortcuts.at(0).id == QStringLiteral("static-zoom"), "buildShortcutList sets id");
    check(shortcuts.at(1).options.value(QStringLiteral("preferred_trigger")).toString() == QStringLiteral("CTRL+2"),
          "buildShortcutList sets preferred_trigger");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
