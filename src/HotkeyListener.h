#pragma once

#include <QObject>
#include <QString>
#include <QVector>

class QSocketNotifier;
typedef struct _XDisplay Display;

// Global hotkeys via X11 XGrabKey. Works on X11 sessions (and XWayland only
// for keys pressed while an X client has focus, so not truly global on Wayland).
class HotkeyListener : public QObject
{
    Q_OBJECT
public:
    struct Binding {
        QString name;
        unsigned int keysym; // X keysym, e.g. XK_1
        unsigned int modifiers; // X modifier mask, e.g. ControlMask
    };

    explicit HotkeyListener(QObject *parent = nullptr);
    ~HotkeyListener() override;

    bool registerBinding(const Binding &binding);
    bool start();

signals:
    void triggered(const QString &name);

private:
    void onReadable();

    Display *m_display = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    QVector<Binding> m_bindings;
};
