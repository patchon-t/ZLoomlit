#pragma once

#include <QDBusObjectPath>
#include <QObject>
#include <QString>
#include <QVariantMap>

// Global shortcuts via org.freedesktop.portal.GlobalShortcuts (Wayland).
// Emits triggered(id) with the shortcut id we registered, e.g. "static-zoom".
class PortalShortcuts : public QObject
{
    Q_OBJECT
public:
    explicit PortalShortcuts(QObject *parent = nullptr);

    // Creates a session and binds `id` to `preferredTrigger` (XDG syntax, e.g. "CTRL+1").
    // Binding completes asynchronously; check bound() / the boundFailed() signal.
    void bind(const QString &id, const QString &description, const QString &preferredTrigger);

    bool available() const;

signals:
    void triggered(const QString &id);
    void bindFailed(const QString &reason);

public slots:
    void onActivated(QDBusObjectPath session, QString shortcutId,
                     quint64 timestamp, QVariantMap options);

private:
    QString m_sessionHandle;
};
