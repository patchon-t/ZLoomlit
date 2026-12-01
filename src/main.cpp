#include "HotkeyListener.h"
#include "TrayController.h"
#include "ZoomOverlay.h"

#include <QApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>

#include <X11/keysym.h>
#include <X11/X.h>

static QPointer<ZoomOverlay> g_overlay;

// Freeze the screen under the cursor and open a zoom overlay on it.
static void startStaticZoom()
{
    if (g_overlay) {
        return; // already active
    }
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }

    // Works on X11. On Wayland, Qt cannot read other windows' pixels; that
    // needs the xdg-desktop-portal ScreenCast path (not implemented yet).
    const QPixmap snapshot = screen->grabWindow(0);
    if (snapshot.isNull()) {
        return;
    }

    auto *overlay = new ZoomOverlay(snapshot);
    overlay->setGeometry(screen->geometry());
    g_overlay = overlay;
    overlay->show();
    overlay->activateWindow();
    overlay->raise();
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

    HotkeyListener hotkeys;
    hotkeys.registerBinding({QStringLiteral("static-zoom"), XK_1, ControlMask});
    if (!hotkeys.start()) {
        qWarning("ZLoomlit: could not open X display; hotkeys disabled.");
    }
    QObject::connect(&hotkeys, &HotkeyListener::triggered, &app, [](const QString &name) {
        if (name == QLatin1String("static-zoom")) {
            startStaticZoom();
        }
    });

    return app.exec();
}
