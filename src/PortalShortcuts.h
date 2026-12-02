#pragma once

#include <QDBusObjectPath>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>

// Global shortcuts via org.freedesktop.portal.GlobalShortcuts (Wayland).
// Emits triggered(id) with the id of the shortcut that fired.
class PortalShortcuts : public QObject
{
    Q_OBJECT
public:
    struct Spec {
        QString id;          // e.g. "static-zoom"
        QString description; // shown in the desktop's shortcut settings
        QString trigger;     // XDG syntax, e.g. "CTRL+1"
    };

    explicit PortalShortcuts(QObject *parent = nullptr);

    // Creates one session and binds all `specs` in it. Completion is async;
    // failures are reported through bindFailed().
    void bind(const QList<Spec> &specs);

    bool available() const;

signals:
    void triggered(const QString &id);
    void bindFailed(const QString &reason);

public slots:
    // Session arrives as an object path. Qt only delivers it to a QDBusObjectPath slot.
    void onActivated(QDBusObjectPath session, QString shortcutId,
                     quint64 timestamp, QVariantMap options);

private:
    QString m_sessionHandle;
};
