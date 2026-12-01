#pragma once

#include <QDBusArgument>
#include <QDBusObjectPath>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QVariantMap>
#include <QVector>

#include <functional>

struct PortalShortcut {
    QString id;
    QVariantMap options;
};
Q_DECLARE_METATYPE(PortalShortcut)
Q_DECLARE_METATYPE(QList<PortalShortcut>)

QDBusArgument &operator<<(QDBusArgument &arg, const PortalShortcut &s);
const QDBusArgument &operator>>(const QDBusArgument &arg, PortalShortcut &s);

// Helper QObject to receive xdg-desktop-portal Request::Response signals via QtDBus SLOT().
class PortalRequestWatcher : public QObject
{
    Q_OBJECT
public:
    using Callback = std::function<void(uint, const QVariantMap &)>;
    explicit PortalRequestWatcher(Callback cb, QObject *parent = nullptr);

public slots:
    void onResponse(uint code, const QVariantMap &results);

private:
    Callback m_cb;
};

// Wayland xdg-desktop-portal backend for Screenshot, ScreenCast, and GlobalShortcuts.
class PortalBackend : public QObject
{
    Q_OBJECT
public:
    struct ShortcutSpec {
        QString id;
        QString description;
        QString preferredTrigger; // e.g. "CTRL+1"
    };

    explicit PortalBackend(QObject *parent = nullptr);

    static bool isWaylandSession();
    static QString parsePortalUri(const QString &uri);
    static QList<PortalShortcut> buildShortcutList(const QVector<ShortcutSpec> &specs);

    bool isAvailable() const;
    void startGlobalShortcuts(const QVector<ShortcutSpec> &specs);
    void requestScreenshot(std::function<void(const QPixmap &)> callback);
    void requestScreenCast(std::function<void(quint32 pipewireNodeId)> callback);

signals:
    void shortcutTriggered(const QString &id);
    void portalError(const QString &message);

private slots:
    void onGlobalShortcutActivated(const QDBusObjectPath &sessionHandle,
                                   const QString &shortcutId,
                                   qulonglong timestamp,
                                   const QVariantMap &options);

private:
    QString nextToken(const QString &prefix);
    QString requestPathForToken(const QString &token) const;
    void watchRequest(const QString &requestPath, PortalRequestWatcher::Callback cb);

    int m_counter = 0;
    QString m_shortcutsSession;
    QString m_screenCastSession;
};
