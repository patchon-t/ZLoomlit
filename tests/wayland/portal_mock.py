#!/usr/bin/env python3
"""Minimal stand-in for xdg-desktop-portal, for testing ZLoomlit's Wayland path.

Implements GlobalShortcuts (CreateSession, BindShortcuts, Activated) and
Screenshot (Screenshot). Test hook: test.Trigger(id) fires Activated.
Every call is logged to $PORTAL_MOCK_LOG.
"""
import os
import sys

import dbus
import dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)

BUS_NAME = "org.freedesktop.portal.Desktop"
PATH = "/org/freedesktop/portal/desktop"
LOG = os.environ.get("PORTAL_MOCK_LOG", "/tmp/portal_mock.log")
SCREENSHOT_URI = os.environ.get("PORTAL_MOCK_SCREENSHOT", "file:///tmp/zl-desktop.png")


def log(msg):
    with open(LOG, "a") as f:
        f.write(msg + "\n")


def request_path(sender, token):
    s = sender.lstrip(":").replace(".", "_")
    return f"{PATH}/request/{s}/{token}"


class Portal(dbus.service.Object):
    def __init__(self, bus):
        super().__init__(bus, PATH)
        self.session = None

    def _respond(self, path, results):
        # Emit Response on the request object after the method reply is sent.
        GLib.idle_add(lambda: (bus_emit(path, results), False)[1])

    # --- GlobalShortcuts ---
    @dbus.service.method("org.freedesktop.portal.GlobalShortcuts",
                         in_signature="a{sv}", out_signature="o", sender_keyword="sender")
    def CreateSession(self, options, sender=None):
        token = str(options.get("handle_token", "t"))
        sess = f"{PATH}/session/{sender.lstrip(':').replace('.', '_')}/{token}"
        self.session = sess
        log(f"CreateSession sender={sender} token={token}")
        self._respond(request_path(sender, token),
                      {"session_handle": dbus.ObjectPath(sess)})
        return dbus.ObjectPath(request_path(sender, token))

    @dbus.service.method("org.freedesktop.portal.GlobalShortcuts",
                         in_signature="oa(sa{sv})sa{sv}", out_signature="o", sender_keyword="sender")
    def BindShortcuts(self, session, shortcuts, parent, options, sender=None):
        token = str(options.get("handle_token", "t"))
        ids = [(str(s[0]), dict(s[1])) for s in shortcuts]
        log(f"BindShortcuts session={session} shortcuts={ids}")
        self._respond(request_path(sender, token), {"shortcuts": dbus.Array([], signature="(sa{sv})")})
        return dbus.ObjectPath(request_path(sender, token))

    @dbus.service.signal("org.freedesktop.portal.GlobalShortcuts", signature="osta{sv}")
    def Activated(self, session, shortcut_id, timestamp, options):
        pass

    # --- Screenshot ---
    @dbus.service.method("org.freedesktop.portal.Screenshot",
                         in_signature="sa{sv}", out_signature="o", sender_keyword="sender")
    def Screenshot(self, parent, options, sender=None):
        token = str(options.get("handle_token", "t"))
        log(f"Screenshot sender={sender} interactive={options.get('interactive')}")
        self._respond(request_path(sender, token), {"uri": SCREENSHOT_URI})
        return dbus.ObjectPath(request_path(sender, token))

    # --- test hook ---
    @dbus.service.method("org.zloomlit.Test", in_signature="s", out_signature="")
    def Trigger(self, shortcut_id):
        log(f"Trigger {shortcut_id}")
        if self.session:
            self.Activated(dbus.ObjectPath(self.session), shortcut_id, dbus.UInt64(0), {})


def bus_emit(path, results):
    """Emit Response(0, results) from the given request path."""
    bus.get_connection()  # ensure connection
    sig = dbus.lowlevel.SignalMessage(path, "org.freedesktop.portal.Request", "Response")
    sig.append(dbus.UInt32(0), signature="u")
    sig.append(dbus.Dictionary(results, signature="sv"), signature=None)
    bus.get_connection().send_message(sig)


if __name__ == "__main__":
    bus = dbus.SessionBus()
    name = dbus.service.BusName(BUS_NAME, bus)
    portal = Portal(bus)
    log("ready")
    print("portal mock ready", flush=True)
    GLib.MainLoop().run()
