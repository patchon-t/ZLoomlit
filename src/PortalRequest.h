#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

// One xdg-desktop-portal request. Portal methods return a Request object path;
// the answer arrives later as a Response signal on that path. We compute the
// path from our handle_token up front so we can subscribe before the call.
class PortalRequest : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *kService = "org.freedesktop.portal.Desktop";
    static constexpr const char *kObjectPath = "/org/freedesktop/portal/desktop";

    // Fresh handle_token. Only [A-Za-z0-9_] so it is a valid object path element.
    static QString newToken();

    // Request path the portal uses for a call made with `token`.
    static QString requestPath(const QString &token);

    // Subscribe to the Response for `token`. Emits response() once, then deletes itself.
    explicit PortalRequest(const QString &token, QObject *parent = nullptr);

signals:
    // code 0 = success, 1 = cancelled by user, 2 = other error.
    void response(uint code, const QVariantMap &results);

private slots:
    void onResponse(uint code, const QVariantMap &results);

private:
    QString m_path;
};
