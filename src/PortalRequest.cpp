#include "PortalRequest.h"

#include <QDBusConnection>

QString PortalRequest::newToken()
{
    static int counter = 0;
    return QStringLiteral("zloomlit%1").arg(++counter);
}

QString PortalRequest::requestPath(const QString &token)
{
    // Sender is our unique bus name without ':' and with '.' replaced by '_'.
    QString sender = QDBusConnection::sessionBus().baseService();
    sender.remove(QLatin1Char(':'));
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
}

PortalRequest::PortalRequest(const QString &token, QObject *parent)
    : QObject(parent)
    , m_path(requestPath(token))
{
    QDBusConnection::sessionBus().connect(QLatin1String(kService), m_path,
                                          QStringLiteral("org.freedesktop.portal.Request"),
                                          QStringLiteral("Response"),
                                          this, SLOT(onResponse(uint, QVariantMap)));
}

void PortalRequest::onResponse(uint code, const QVariantMap &results)
{
    emit response(code, results);
    deleteLater();
}
