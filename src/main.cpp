#include "Capture.h"
#include "DrawOverlay.h"
#include "HotkeyListener.h"
#include "Platform.h"
#include "PortalShortcuts.h"
#include "TrayController.h"
#include "ZoomOverlay.h"

#include <QApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QTimer>
#include <QtGlobal>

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
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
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
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ZLoomlit"));
    app.setQuitOnLastWindowClosed(false); // live in the tray

    TrayController tray;
    QObject::connect(&tray, &TrayController::staticZoomRequested, &app,
                     []() { startOverlay(Mode::StaticZoom); });
    QObject::connect(&tray, &TrayController::quitRequested, &app, &QApplication::quit);
    tray.show();

    if (isWaylandSession()) {
        // Wayland: global shortcuts go through the portal.
        QList<PortalShortcuts::Spec> specs;
        for (const Action &a : kActions) {
            specs.append({a.id, a.description, a.trigger});
        }
        auto *shortcuts = new PortalShortcuts(&app);
        QObject::connect(shortcuts, &PortalShortcuts::triggered, &app, &startById);
        QObject::connect(shortcuts, &PortalShortcuts::bindFailed, &app, [](const QString &why) {
            qWarning("ZLoomlit: global shortcuts unavailable: %s", qPrintable(why));
        });
        shortcuts->bind(specs);
    } else {
        // X11: XGrabKey on the root window.
        auto *hotkeys = new HotkeyListener(&app);
        for (const Action &a : kActions) {
            hotkeys->registerBinding({a.id, a.keysym, ControlMask});
        }
        if (!hotkeys->start()) {
            qWarning("ZLoomlit: could not open X display; hotkeys disabled.");
        }
        QObject::connect(hotkeys, &HotkeyListener::triggered, &app, &startById);
    }

    return app.exec();
}
