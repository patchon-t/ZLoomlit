#include "PortalBackend.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QGuiApplication>
#include <QUrl>

namespace {
constexpr auto kPortalService = "org.freedesktop.portal.Desktop";
constexpr auto kPortalPath = "/org/freedesktop/portal/desktop";
constexpr auto kRequestIface = "org.freedesktop.portal.Request";
constexpr auto kScreenshotIface = "org.freedesktop.portal.Screenshot";
constexpr auto kScreenCastIface = "org.freedesktop.portal.ScreenCast";
constexpr auto kGlobalShortcutsIface = "org.freedesktop.portal.GlobalShortcuts";

void registerMetaTypes()
{
    static bool registered = false;
    if (!registered) {
        qDBusRegisterMetaType<PortalShortcut>();
        qDBusRegisterMetaType<QList<PortalShortcut>>();
        registered = true;
    }
}
} // namespace

QDBusArgument &operator<<(QDBusArgument &arg, const PortalShortcut &s)
{
    arg.beginStructure();
    arg << s.id << s.options;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, PortalShortcut &s)
{
    arg.beginStructure();
    arg >> s.id >> s.options;
    arg.endStructure();
    return arg;
}

PortalRequestWatcher::PortalRequestWatcher(Callback cb, QObject *parent)
    : QObject(parent)
    , m_cb(std::move(cb))
{
}

void PortalRequestWatcher::onResponse(uint code, const QVariantMap &results)
{
    if (m_cb) {
        m_cb(code, results);
    }
    deleteLater();
}

PortalBackend::PortalBackend(QObject *parent) : QObject(parent)
{
    registerMetaTypes();
}

bool PortalBackend::isWaylandSession()
{
    if (QGuiApplication::instance()) {
        const QString platform = QGuiApplication::platformName();
        if (platform.contains(QLatin1String("wayland"), Qt::CaseInsensitive)) {
            return true;
        }
    }
    return qEnvironmentVariable("XDG_SESSION_TYPE").compare(QLatin1String("wayland"), Qt::CaseInsensitive) == 0;
}

QString PortalBackend::parsePortalUri(const QString &uri)
{
    const QUrl url(uri);
    if (url.isLocalFile()) {
        return url.toLocalFile();
    }
    return {};
}

QList<PortalShortcut> PortalBackend::buildShortcutList(const QVector<ShortcutSpec> &specs)
{
    QList<PortalShortcut> out;
    out.reserve(specs.size());
    for (const ShortcutSpec &spec : specs) {
        PortalShortcut item;
        item.id = spec.id;
        item.options.insert(QStringLiteral("description"), spec.description);
        if (!spec.preferredTrigger.isEmpty()) {
            item.options.insert(QStringLiteral("preferred_trigger"), spec.preferredTrigger);
        }
        out.append(std::move(item));
    }
    return out;
}

bool PortalBackend::isAvailable() const
{
    QDBusInterface iface(QLatin1String(kPortalService),
                         QLatin1String(kPortalPath),
                         QLatin1String(kScreenshotIface),
                         QDBusConnection::sessionBus());
    return iface.isValid();
}

QString PortalBackend::nextToken(const QString &prefix)
{
    return QStringLiteral("%1_%2").arg(prefix).arg(++m_counter);
}

QString PortalBackend::requestPathForToken(const QString &token) const
{
    QString sender = QDBusConnection::sessionBus().baseService();
    sender.remove(QLatin1Char(':'));
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
}

void PortalBackend::watchRequest(const QString &requestPath, PortalRequestWatcher::Callback cb)
{
    auto *watcher = new PortalRequestWatcher(std::move(cb), this);
    QDBusConnection::sessionBus().connect(QLatin1String(kPortalService),
                                          requestPath,
                                          QLatin1String(kRequestIface),
                                          QStringLiteral("Response"),
                                          watcher,
                                          SLOT(onResponse(uint,QVariantMap)));
}

void PortalBackend::startGlobalShortcuts(const QVector<ShortcutSpec> &specs)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QLatin1String(kPortalService),
                QLatin1String(kPortalPath),
                QLatin1String(kGlobalShortcutsIface),
                QStringLiteral("Activated"),
                this,
                SLOT(onGlobalShortcutActivated(QDBusObjectPath,QString,qulonglong,QVariantMap)));

    const QString handleToken = nextToken(QStringLiteral("gs_req"));
    const QString sessionToken = nextToken(QStringLiteral("gs_sess"));

    watchRequest(requestPathForToken(handleToken), [this, specs](uint code, const QVariantMap &results) {
        if (code != 0) {
            emit portalError(tr("GlobalShortcuts CreateSession failed (%1).").arg(code));
            return;
        }
        m_shortcutsSession = results.value(QStringLiteral("session_handle")).toString();
        QDBusMessage bindCall = QDBusMessage::createMethodCall(
            QLatin1String(kPortalService),
            QLatin1String(kPortalPath),
            QLatin1String(kGlobalShortcutsIface),
            QStringLiteral("BindShortcuts"));
        QVariantMap opts;
        opts.insert(QStringLiteral("handle_token"), nextToken(QStringLiteral("gs_bind")));
        bindCall << QVariant::fromValue(QDBusObjectPath(m_shortcutsSession))
                 << QVariant::fromValue(buildShortcutList(specs))
                 << QString()
                 << opts;
        QDBusConnection::sessionBus().asyncCall(bindCall);
    });

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QLatin1String(kPortalService),
        QLatin1String(kPortalPath),
        QLatin1String(kGlobalShortcutsIface),
        QStringLiteral("CreateSession"));
    QVariantMap opts;
    opts.insert(QStringLiteral("handle_token"), handleToken);
    opts.insert(QStringLiteral("session_handle_token"), sessionToken);
    msg << opts;
    bus.asyncCall(msg);
}

void PortalBackend::onGlobalShortcutActivated(const QDBusObjectPath &,
                                              const QString &shortcutId,
                                              qulonglong,
                                              const QVariantMap &)
{
    emit shortcutTriggered(shortcutId);
}

void PortalBackend::requestScreenshot(std::function<void(const QPixmap &)> callback)
{
    const QString token = nextToken(QStringLiteral("shot"));
    watchRequest(requestPathForToken(token),
                 [this, callback = std::move(callback)](uint code, const QVariantMap &results) {
                     if (code != 0) {
                         emit portalError(tr("Screenshot portal cancelled or failed (%1).").arg(code));
                         callback(QPixmap());
                         return;
                     }
                     const QString filePath = parsePortalUri(results.value(QStringLiteral("uri")).toString());
                     callback(filePath.isEmpty() ? QPixmap() : QPixmap(filePath));
                 });

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QLatin1String(kPortalService),
        QLatin1String(kPortalPath),
        QLatin1String(kScreenshotIface),
        QStringLiteral("Screenshot"));
    QVariantMap opts;
    opts.insert(QStringLiteral("handle_token"), token);
    opts.insert(QStringLiteral("interactive"), false);
    msg << QString() << opts;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void PortalBackend::requestScreenCast(std::function<void(quint32 pipewireNodeId)> callback)
{
    const QString handleToken = nextToken(QStringLiteral("sc_req"));
    const QString sessionToken = nextToken(QStringLiteral("sc_sess"));

    watchRequest(requestPathForToken(handleToken),
                 [this, callback = std::move(callback)](uint code, const QVariantMap &results) mutable {
                     if (code != 0) {
                         emit portalError(tr("ScreenCast CreateSession failed (%1).").arg(code));
                         callback(0);
                         return;
                     }
                     m_screenCastSession = results.value(QStringLiteral("session_handle")).toString();

                     const QString selToken = nextToken(QStringLiteral("sc_sel"));
                     watchRequest(requestPathForToken(selToken),
                                  [this, callback = std::move(callback)](uint selCode, const QVariantMap &) mutable {
                                      if (selCode != 0) {
                                          emit portalError(tr("ScreenCast SelectSources failed (%1).").arg(selCode));
                                          callback(0);
                                          return;
                                      }
                                      const QString startToken = nextToken(QStringLiteral("sc_start"));
                                      watchRequest(requestPathForToken(startToken),
                                                   [this, callback = std::move(callback)](
                                                       uint startCode, const QVariantMap &startRes) {
                                                       if (startCode != 0) {
                                                           emit portalError(
                                                               tr("ScreenCast Start failed (%1).").arg(startCode));
                                                           callback(0);
                                                           return;
                                                       }
                                                       quint32 nodeId = 0;
                                                       const QVariant streamsVar =
                                                           startRes.value(QStringLiteral("streams"));
                                                       const QDBusArgument arg = streamsVar.value<QDBusArgument>();
                                                       arg.beginArray();
                                                       if (!arg.atEnd()) {
                                                           arg.beginStructure();
                                                           arg >> nodeId;
                                                           QVariantMap streamProps;
                                                           arg >> streamProps;
                                                           arg.endStructure();
                                                       }
                                                       arg.endArray();
                                                       callback(nodeId);
                                                   });

                                      QDBusMessage startMsg = QDBusMessage::createMethodCall(
                                          QLatin1String(kPortalService),
                                          QLatin1String(kPortalPath),
                                          QLatin1String(kScreenCastIface),
                                          QStringLiteral("Start"));
                                      QVariantMap startOpts;
                                      startOpts.insert(QStringLiteral("handle_token"), startToken);
                                      startMsg << QVariant::fromValue(QDBusObjectPath(m_screenCastSession))
                                               << QString() << startOpts;
                                      QDBusConnection::sessionBus().asyncCall(startMsg);
                                  });

                     QDBusMessage selMsg = QDBusMessage::createMethodCall(
                         QLatin1String(kPortalService),
                         QLatin1String(kPortalPath),
                         QLatin1String(kScreenCastIface),
                         QStringLiteral("SelectSources"));
                     QVariantMap selOpts;
                     selOpts.insert(QStringLiteral("handle_token"), selToken);
                     selOpts.insert(QStringLiteral("types"), static_cast<uint>(1)); // Monitor
                     selMsg << QVariant::fromValue(QDBusObjectPath(m_screenCastSession)) << selOpts;
                     QDBusConnection::sessionBus().asyncCall(selMsg);
                 });

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QLatin1String(kPortalService),
        QLatin1String(kPortalPath),
        QLatin1String(kScreenCastIface),
        QStringLiteral("CreateSession"));
    QVariantMap opts;
    opts.insert(QStringLiteral("handle_token"), handleToken);
    opts.insert(QStringLiteral("session_handle_token"), sessionToken);
    msg << opts;
    QDBusConnection::sessionBus().asyncCall(msg);
}
