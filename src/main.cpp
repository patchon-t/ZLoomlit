#include "Capture.h"
#include "HotkeyListener.h"
#include "Platform.h"
#include "PortalShortcuts.h"
#include "TrayController.h"
#include "ZoomOverlay.h"

#include <QApplication>
#include <QCursor>
#include <QTimer>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QtGlobal>

#include <X11/X.h>
#include <X11/keysym.h>

static QPointer<ZoomOverlay> g_overlay;
static bool g_capturing = false;

static void showOverlay(QScreen *screen, const QPixmap &snapshot)
{
    auto *overlay = new ZoomOverlay(snapshot);
    g_overlay = overlay;
    overlay->setScreen(screen);
    overlay->showFullScreen();
    overlay->activateWindow();
    overlay->raise();

    // Debug hook for tests: save what the overlay paints, to check the zoom output.
    const QByteArray dumpPath = qgetenv("ZLOOMLIT_DUMP_OVERLAY");
    if (!dumpPath.isEmpty()) {
        QTimer::singleShot(500, overlay, [overlay, dumpPath]() {
            overlay->grab().save(QString::fromLocal8Bit(dumpPath));
        });
    }
}

// Freeze the screen under the cursor and open a zoom overlay on it.
static void startStaticZoom()
{
    if (g_overlay || g_capturing) {
        return; // already active or capture in flight
    }
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }

    g_capturing = true;
    captureScreen(screen, [screen](QPixmap snapshot) {
        g_capturing = false;
        if (snapshot.isNull()) {
            qWarning("ZLoomlit: screen capture failed");
            return;
        }
        showOverlay(screen, snapshot);
    });
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ZLoomlit"));
    app.setQuitOnLastWindowClosed(false); // live in the tray

    TrayController tray;
    QObject::connect(&tray, &TrayController::staticZoomRequested, &app, &startStaticZoom);
    QObject::connect(&tray, &TrayController::quitRequested, &app, &QApplication::quit);
    tray.show();

    const QString zoomId = QStringLiteral("static-zoom");

    if (isWaylandSession()) {
        // Wayland: global shortcuts go through the portal.
        auto *shortcuts = new PortalShortcuts(&app);
        QObject::connect(shortcuts, &PortalShortcuts::triggered, &app, [zoomId](const QString &id) {
            if (id == zoomId) startStaticZoom();
        });
        QObject::connect(shortcuts, &PortalShortcuts::bindFailed, &app, [](const QString &why) {
            qWarning("ZLoomlit: global shortcut unavailable: %s", qPrintable(why));
        });
        shortcuts->bind(zoomId, QStringLiteral("Static zoom"), QStringLiteral("CTRL+1"));
    } else {
        // X11: XGrabKey on the root window.
        auto *hotkeys = new HotkeyListener(&app);
        hotkeys->registerBinding({zoomId, XK_1, ControlMask});
        if (!hotkeys->start()) {
            qWarning("ZLoomlit: could not open X display; hotkeys disabled.");
        }
        QObject::connect(hotkeys, &HotkeyListener::triggered, &app, [zoomId](const QString &name) {
            if (name == zoomId) startStaticZoom();
        });
    }

    return app.exec();
}
