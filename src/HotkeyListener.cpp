#include "HotkeyListener.h"

#include <QSocketNotifier>

#include <X11/Xlib.h>
#include <X11/keysym.h>

// NumLock (Mod2) and CapsLock (Lock) are part of the grab state, so each
// binding is grabbed in all four combinations; otherwise it only works when
// those keys are off.
static const unsigned int kLockMasks[] = {0, LockMask, Mod2Mask, LockMask | Mod2Mask};

HotkeyListener::HotkeyListener(QObject *parent) : QObject(parent) {}

HotkeyListener::~HotkeyListener()
{
    if (m_display) {
        XCloseDisplay(m_display);
    }
}

bool HotkeyListener::registerBinding(const Binding &binding)
{
    m_bindings.append(binding);
    return true;
}

bool HotkeyListener::start()
{
    m_display = XOpenDisplay(nullptr);
    if (!m_display) {
        return false;
    }

    Window root = DefaultRootWindow(m_display);
    for (const Binding &b : m_bindings) {
        KeyCode code = XKeysymToKeycode(m_display, b.keysym);
        if (code == 0) {
            continue;
        }
        for (unsigned int lock : kLockMasks) {
            XGrabKey(m_display, code, b.modifiers | lock, root, True,
                     GrabModeAsync, GrabModeAsync);
        }
    }
    XSelectInput(m_display, root, KeyPressMask);
    XFlush(m_display);

    // Wake the Qt event loop whenever the X connection has events.
    m_notifier = new QSocketNotifier(ConnectionNumber(m_display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &HotkeyListener::onReadable);
    return true;
}

void HotkeyListener::onReadable()
{
    while (XPending(m_display)) {
        XEvent ev;
        XNextEvent(m_display, &ev);
        if (ev.type != KeyPress) {
            continue;
        }
        const KeySym sym = XLookupKeysym(&ev.xkey, 0);
        const unsigned int state = ev.xkey.state & (ControlMask | ShiftMask | Mod1Mask | Mod4Mask);
        for (const Binding &b : m_bindings) {
            if (b.keysym == sym && b.modifiers == state) {
                emit triggered(b.name);
            }
        }
    }
}
