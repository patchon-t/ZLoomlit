#include "PortalShortcuts.h"
#include "PortalRequest.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>

namespace {

// Matches the portal's a(sa{sv}) shortcut list entry.
struct PortalShortcut {
    QString id;
    QVariantMap properties;
};
using PortalShortcutList = QList<PortalShortcut>;

QDBusArgument &operator<<(QDBusArgument &arg, const PortalShortcut &s)
{
    arg.beginStructure();
    arg << s.id << s.properties;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, PortalShortcut &s)
{
    arg.beginStructure();
    arg >> s.id >> s.properties;
    arg.endStructure();
    return arg;
}

const QString kIface = QStringLiteral("org.freedesktop.portal.GlobalShortcuts");

QDBusMessage call(const QString &method)
{
    return QDBusMessage::createMethodCall(QLatin1String(PortalRequest::kService),
                                          QLatin1String(PortalRequest::kObjectPath),
                                          kIface, method);
}

} // namespace

Q_DECLARE_METATYPE(PortalShortcut)
Q_DECLARE_METATYPE(PortalShortcutList)

PortalShortcuts::PortalShortcuts(QObject *parent) : QObject(parent)
{
    // QDBus only accepts a QDBusObjectPath slot argument once that metatype is
    // registered; without this the subscription below silently fails.
    qDBusRegisterMetaType<QDBusObjectPath>();
    qDBusRegisterMetaType<PortalShortcut>();
    qDBusRegisterMetaType<PortalShortcutList>();

    const bool ok = QDBusConnection::sessionBus().connect(
        QLatin1String(PortalRequest::kService), QLatin1String(PortalRequest::kObjectPath),
        kIface, QStringLiteral("Activated"), this,
        SLOT(onActivated(QDBusObjectPath,QString,quint64,QVariantMap)));
    if (!ok) {
        qWarning("ZLoomlit: could not subscribe to GlobalShortcuts.Activated");
    }
}

bool PortalShortcuts::available() const
{
    QDBusReply<QVariant> reply = QDBusConnection::sessionBus().call(
        QDBusMessage::createMethodCall(QLatin1String(PortalRequest::kService),
                                       QLatin1String(PortalRequest::kObjectPath),
                                       QStringLiteral("org.freedesktop.DBus.Properties"),
                                       QStringLiteral("Get")) << kIface << QStringLiteral("version"));
    return reply.isValid();
}

void PortalShortcuts::bind(const QList<Spec> &specs)
{
    const QString token = PortalRequest::newToken();
    auto *createReq = new PortalRequest(token, this);

    connect(createReq, &PortalRequest::response, this,
            [this, specs](uint code, const QVariantMap &results) {
                if (code != 0) {
                    emit bindFailed(QStringLiteral("CreateSession failed (code %1)").arg(code));
                    return;
                }
                // The portal sends session_handle as an object path, which
                // QVariant::toString() does not convert, so unwrap it explicitly.
                const QVariant handle = results.value(QStringLiteral("session_handle"));
                m_sessionHandle = handle.canConvert<QDBusObjectPath>()
                                      ? handle.value<QDBusObjectPath>().path()
                                      : handle.toString();
                if (m_sessionHandle.isEmpty()) {
                    emit bindFailed(QStringLiteral("CreateSession returned no session handle"));
                    return;
                }

                PortalShortcutList list;
                for (const Spec &spec : specs) {
                    PortalShortcut shortcut;
                    shortcut.id = spec.id;
                    shortcut.properties.insert(QStringLiteral("description"), spec.description);
                    shortcut.properties.insert(QStringLiteral("preferred_trigger"), spec.trigger);
                    list.append(shortcut);
                }

                const QString bindToken = PortalRequest::newToken();
                auto *bindReq = new PortalRequest(bindToken, this);
                connect(bindReq, &PortalRequest::response, this,
                        [this](uint bindCode, const QVariantMap &) {
                            if (bindCode != 0) {
                                emit bindFailed(QStringLiteral("BindShortcuts failed (code %1)")
                                                    .arg(bindCode));
                            }
                        });

                QDBusMessage msg = call(QStringLiteral("BindShortcuts"));
                msg << QVariant::fromValue(QDBusObjectPath(m_sessionHandle))
                    << QVariant::fromValue(list)
                    << QStringLiteral("")
                    << QVariant::fromValue(QVariantMap{{QStringLiteral("handle_token"), bindToken}});
                QDBusConnection::sessionBus().send(msg);
            });

    QDBusMessage msg = call(QStringLiteral("CreateSession"));
    msg << QVariant::fromValue(QVariantMap{
        {QStringLiteral("handle_token"), token},
        {QStringLiteral("session_handle_token"), PortalRequest::newToken()},
    });
    QDBusMessage reply = QDBusConnection::sessionBus().call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        emit bindFailed(reply.errorMessage());
    }
}

void PortalShortcuts::onActivated(QDBusObjectPath session, QString shortcutId,
                                  quint64, QVariantMap)
{
    if (session.path() == m_sessionHandle) {
        emit triggered(shortcutId);
    }
}
