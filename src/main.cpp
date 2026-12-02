#include "Capture.h"
#include "DrawOverlay.h"
#include "HotkeyListener.h"
#include "Platform.h"
#include "PortalShortcuts.h"
#include "TrayController.h"
#include "ZoomOverlay.h"

#include <QApplication>
#include <QCursor>
#include <QDir>
#include <QGuiApplication>
#include <QLockFile>
#include <QPointer>
#include <QScreen>
#include <QStandardPaths>

#include <X11/X.h>
#include <X11/keysym.h>

namespace {

enum class Mode { StaticZoom, Draw };

struct Action {
    QString id;
    Mode mode;
    unsigned int keysym; // X11
    QString trigger;     // XDG syntax for the portal
    QString description;
};

// Ctrl+1 static zoom, Ctrl+2 draw. Both backends read this table.
const QList<Action> kActions = {
    {QStringLiteral("static-zoom"), Mode::StaticZoom, XK_1, QStringLiteral("CTRL+1"),
     QStringLiteral("Static zoom")},
    {QStringLiteral("draw"), Mode::Draw, XK_2, QStringLiteral("CTRL+2"),
     QStringLiteral("Draw on screen")},
};

QPointer<QWidget> g_overlay;
bool g_capturing = false;

void showOverlay(Mode mode, QScreen *screen, const QPixmap &snapshot)
{
    QWidget *overlay = nullptr;
    if (mode == Mode::Draw) {
        overlay = new DrawOverlay(snapshot);
    } else {
        overlay = new ZoomOverlay(snapshot);
    }
    g_overlay = overlay;
    // Set geometry explicitly: without a window manager (X11 with no WM),
    // showFullScreen() alone leaves the window at its default size.
    overlay->setScreen(screen);
    overlay->setGeometry(screen->geometry());
    overlay->showFullScreen();
    overlay->activateWindow();
    overlay->raise();

    // Debug hook for tests: save what the overlay paints.
    const QByteArray dumpPath = qgetenv("ZLOOMLIT_DUMP_OVERLAY");
    if (!dumpPath.isEmpty()) {
        QTimer::singleShot(500, overlay, [overlay, dumpPath]() {
            overlay->grab().save(QString::fromLocal8Bit(dumpPath));
        });
    }
}

// Freeze the screen under the cursor and open the overlay for `mode`.
void startOverlay(Mode mode)
{
    if (g_overlay || g_capturing) {
        return; // one overlay at a time
    }
#include <functional>

static QPointer<ZoomOverlay> g_overlay;
static QPointer<SnipOverlay> g_snipOverlay;
static QPointer<LiveZoomOverlay> g_liveZoom;

static QScreen *targetScreen()
{
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    return screen ? screen : QGuiApplication::primaryScreen();
}

static void captureScreen(PortalBackend &portal, std::function<void(const QPixmap &, QScreen *)> done)
{
    QScreen *screen = targetScreen();
    if (!screen) {
        return;
    }
    if (PortalBackend::isWaylandSession() && portal.isAvailable()) {
        portal.requestScreenshot([screen, done = std::move(done)](const QPixmap &snap) {
            if (!snap.isNull()) {
                done(snap, screen);
            }
        });
        return;
    }
    const QPixmap snap = screen->grabWindow(0);
    if (!snap.isNull()) {
        done(snap, screen);
    }
}

    g_capturing = true;
    captureScreen(screen, [mode, screen](QPixmap snapshot) {
        g_capturing = false;
        if (snapshot.isNull()) {
            qWarning("ZLoomlit: screen capture failed");
            return;
        }
        showOverlay(mode, screen, snapshot);
    });
}

void startById(const QString &id)
{
    for (const Action &a : kActions) {
        if (a.id == id) {
            startOverlay(a.mode);
            return;
        }
    }
static void startZoomOrDraw(PortalBackend &portal, bool drawMode)
{
    if (g_overlay || g_snipOverlay) {
        return;
    }
    captureScreen(portal, [drawMode](const QPixmap &snapshot, QScreen *screen) {
        if (g_overlay || g_snipOverlay) {
            return;
        }
        auto *overlay = new ZoomOverlay(snapshot, drawMode);
        overlay->setGeometry(screen->geometry());
        g_overlay = overlay;
        overlay->showFullScreen();
        overlay->activateWindow();
        overlay->raise();
    });
}

static void startSnip(PortalBackend &portal, TrayController &tray)
{
    if (g_overlay || g_snipOverlay) {
        return;
    }
    captureScreen(portal, [&tray](const QPixmap &snapshot, QScreen *screen) {
        if (g_overlay || g_snipOverlay) {
            return;
        }
        auto *snip = new SnipOverlay(snapshot);
        snip->setGeometry(screen->geometry());
        g_snipOverlay = snip;
        QObject::connect(snip, &SnipOverlay::snippedToClipboard, &tray, [&tray]() {
            tray.showMessage(QStringLiteral("ZLoomlit"), QObject::tr("Snip copied to clipboard."));
        });
        QObject::connect(snip, &SnipOverlay::snippedToFile, &tray, [&tray](const QString &path) {
            tray.showMessage(QStringLiteral("ZLoomlit"), QObject::tr("Saved snip to %1").arg(path));
        });
        snip->showFullScreen();
        snip->activateWindow();
        snip->raise();
    });
}

static void toggleLiveZoom()
{
    if (g_liveZoom) {
        g_liveZoom->close();
        return;
    }
    auto *live = new LiveZoomOverlay();
    g_liveZoom = live;
    live->show();
}

static void toggleRecording(ScreenRecorder &recorder, TrayController &tray)
{
    if (recorder.isRecording()) {
        recorder.stopRecording();
        return;
    }
    QScreen *screen = targetScreen();
    if (!screen) {
        return;
    }
    recorder.startRecording(screen->geometry());
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ZLoomlit"));
    app.setQuitOnLastWindowClosed(false); // live in the tray

    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    QLockFile instanceLock(QDir(runtimeDir).filePath(QStringLiteral("zloomlit.lock")));
    instanceLock.setStaleLockTime(0);
    if (!instanceLock.tryLock(100)) {
        qWarning("ZLoomlit is already running.");
        return 0;
    }

    TrayController tray;
    PortalBackend portal;
    ScreenRecorder recorder;

    QObject::connect(&recorder, &ScreenRecorder::recordingStarted, &tray, [&tray](const QString &path) {
        tray.setRecording(true);
        tray.showMessage(QStringLiteral("ZLoomlit"), QObject::tr("Recording to %1").arg(path));
    });
    QObject::connect(&recorder, &ScreenRecorder::recordingStopped, &tray, [&tray](const QString &path) {
        tray.setRecording(false);
        tray.showMessage(QStringLiteral("ZLoomlit"), QObject::tr("Recording saved: %1").arg(path));
    });
    QObject::connect(&recorder, &ScreenRecorder::recordingError, &tray, [&tray](const QString &msg) {
        tray.setRecording(false);
        tray.showMessage(QStringLiteral("ZLoomlit"), msg);
    });

    auto dispatch = [&](const QString &name) {
        if (name == QLatin1String("static-zoom")) {
            startZoomOrDraw(portal, false);
        } else if (name == QLatin1String("draw")) {
            startZoomOrDraw(portal, true);
        } else if (name == QLatin1String("snip")) {
            startSnip(portal, tray);
        } else if (name == QLatin1String("live-zoom")) {
            toggleLiveZoom();
        } else if (name == QLatin1String("record")) {
            toggleRecording(recorder, tray);
        }
    };

    QObject::connect(&tray, &TrayController::staticZoomRequested, &app, [&]() { dispatch(QStringLiteral("static-zoom")); });
    QObject::connect(&tray, &TrayController::drawRequested, &app, [&]() { dispatch(QStringLiteral("draw")); });
    QObject::connect(&tray, &TrayController::snipRequested, &app, [&]() { dispatch(QStringLiteral("snip")); });
    QObject::connect(&tray, &TrayController::liveZoomRequested, &app, [&]() { dispatch(QStringLiteral("live-zoom")); });
    QObject::connect(&tray, &TrayController::recordToggleRequested, &app, [&]() { dispatch(QStringLiteral("record")); });
    QObject::connect(&tray, &TrayController::quitRequested, &app, &QApplication::quit);
    tray.show();

    HotkeyListener hotkeys;
    if (PortalBackend::isWaylandSession() && portal.isAvailable()) {
        portal.startGlobalShortcuts({
            {QStringLiteral("static-zoom"), QObject::tr("Static zoom"), QStringLiteral("CTRL+1")},
            {QStringLiteral("draw"), QObject::tr("Draw annotations"), QStringLiteral("CTRL+2")},
            {QStringLiteral("snip"), QObject::tr("Snip screen"), QStringLiteral("CTRL+3")},
            {QStringLiteral("live-zoom"), QObject::tr("Live zoom"), QStringLiteral("CTRL+4")},
            {QStringLiteral("record"), QObject::tr("Toggle screen recording"), QStringLiteral("CTRL+5")},
        });
        QObject::connect(&portal, &PortalBackend::shortcutTriggered, &app, dispatch);
    } else {
        hotkeys.registerBinding({QStringLiteral("static-zoom"), XK_1, ControlMask});
        hotkeys.registerBinding({QStringLiteral("draw"), XK_2, ControlMask});
        hotkeys.registerBinding({QStringLiteral("snip"), XK_3, ControlMask});
        hotkeys.registerBinding({QStringLiteral("live-zoom"), XK_4, ControlMask});
        hotkeys.registerBinding({QStringLiteral("record"), XK_5, ControlMask});
        if (!hotkeys.start()) {
            qWarning("ZLoomlit: could not open X display; hotkeys disabled.");
        }
        QObject::connect(&hotkeys, &HotkeyListener::triggered, &app, dispatch);
    }

    return app.exec();
}
