# ZLoomlit

Zoom-Lit for Linux: a ZoomIt-style screen zoom tool for the Linux desktop.
Port of [microsoft/ZoomitForMac](https://github.com/microsoft/ZoomitForMac) (MIT).

## Status

- [x] Tray icon and menu
- [x] Static zoom (`Ctrl+1`) on X11: frozen screenshot, zoom with wheel or Up/Down, pan with mouse, exit with Esc or right click
- [x] Draw / typing annotations (`Ctrl+2`, or left-click while zoomed): freehand, shapes (`Shift` line, `Ctrl` rect, `Tab` ellipse, `Ctrl+Shift` arrow), colors (`R`/`G`/`B`/`O`/`Y`/`P`), pen width (`Ctrl+Wheel` / `Ctrl+Up/Down`), undo (`Ctrl+Z`), clear (`E`), whiteboard/blackboard (`W`/`K`), typing (`T`, `Enter` to commit, `Shift+Enter` newline, wheel or `Up/Down` for font size)
- [x] Live zoom (`Ctrl+4`): floating, click-through magnifier lens following the cursor
- [x] Snip to clipboard / file (`Ctrl+3`): drag region, `Enter` / `Ctrl+C` to copy to clipboard, `S` to save PNG, `Esc` to cancel
- [x] Screen recording (`Ctrl+5`): `ffmpeg` screen recording saved to `~/Videos/ZLoomlit_*.mp4`
- [x] Wayland (`xdg-desktop-portal` Screenshot, ScreenCast, and GlobalShortcuts via `Qt6::DBus`)

## Build

Requires Qt 6 (`Widgets`, `Gui`, `DBus`), CMake 3.16+, X11 development headers, and `ffmpeg` (optional, for screen recording).

```sh
sudo apt install cmake qt6-base-dev libx11-dev ffmpeg
cmake -B build -S .
cmake --build build
./build/zloomlit
```

Run tests:

```sh
ctest --test-dir build --output-on-failure
```

## Wayland

On Wayland, ZLoomlit uses xdg-desktop-portal: `GlobalShortcuts` for Ctrl+1 and
`Screenshot` for the frozen image. The portal backend for your desktop must be
running (KDE: `xdg-desktop-portal-kde`). The first Ctrl+1 may prompt you to
confirm the shortcut.

Wayland smoke test (headless Weston plus a mock portal, no real desktop needed):

```sh
sudo apt install weston python3-dbus python3-gi imagemagick
sh tests/wayland/run_smoke.sh
```

Set `ZLOOMLIT_DUMP_OVERLAY=/path/out.png` to save what the overlay paints.

## Notes

- On X11 sessions, global hotkeys use `XGrabKey` and screen capture uses `QScreen::grabWindow`.
- On Wayland sessions, `PortalBackend` uses `org.freedesktop.portal.Desktop` (`Screenshot`, `ScreenCast`, `GlobalShortcuts`).
