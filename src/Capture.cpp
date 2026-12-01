#include "Capture.h"
#include "Platform.h"
#include "PortalRequest.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QScreen>
#include <QUrl>

namespace {

// Crops the portal's full-desktop image down to one screen. The portal
// returns the whole virtual desktop; `k` maps logical coords to image pixels.
QPixmap cropToScreen(const QPixmap &desktop, QScreen *screen)
{
    const QRect virt = QGuiApplication::primaryScreen()->virtualGeometry();
    if (virt.isNull() || desktop.width() == 0) {
        return desktop;
    }
    const double k = double(desktop.width()) / virt.width();
    const QRectF local = QRectF(screen->geometry().translated(-virt.topLeft()));
    return desktop.copy((QRectF(local.x() * k, local.y() * k, local.width() * k, local.height() * k))
                            .toRect());
}

} // namespace

void captureScreen(QScreen *screen, std::function<void(QPixmap)> done)
{
    if (!isWaylandSession()) {
        done(screen->grabWindow(0));
        return;
    }

    const QString token = PortalRequest::newToken();
    auto *req = new PortalRequest(token);
    QObject::connect(req, &PortalRequest::response, screen,
                     [screen, done](uint code, const QVariantMap &results) {
                         if (code != 0) {
                             done(QPixmap());
                             return;
                         }
                         const QString uri = results.value(QStringLiteral("uri")).toString();
                         const QPixmap desktop(QUrl(uri).toLocalFile());
                         done(desktop.isNull() ? QPixmap() : cropToScreen(desktop, screen));
                     });

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QLatin1String(PortalRequest::kService), QLatin1String(PortalRequest::kObjectPath),
        QStringLiteral("org.freedesktop.portal.Screenshot"), QStringLiteral("Screenshot"));
    msg << QStringLiteral("") << QVariant::fromValue(QVariantMap{
        {QStringLiteral("handle_token"), token},
        {QStringLiteral("interactive"), false},
    });
    QDBusMessage reply = QDBusConnection::sessionBus().call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        req->deleteLater();
        done(QPixmap());
    }
}
