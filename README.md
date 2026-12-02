# ZLoomlit

Zoom-Lit for Linux: a ZoomIt-style screen zoom tool for the Linux desktop.
Port of [microsoft/ZoomitForMac](https://github.com/microsoft/ZoomitForMac) (MIT).

## Status

- [x] Tray icon and menu
- [x] Static zoom (Ctrl+1) on X11: frozen screenshot, zoom with wheel or Up/Down, pan with mouse, exit with Esc or right click
- [x] Static zoom (Ctrl+1) on Wayland via xdg-desktop-portal (GlobalShortcuts + Screenshot)
- [x] Draw on screen (Ctrl+2): pen, line (Shift), rectangle (Ctrl), ellipse (Tab), colors, undo, clear, width
- [ ] Typing annotations
- [ ] Live zoom
- [ ] Snip to clipboard / file
- [ ] Screen recording
- [ ] Live zoom on Wayland (xdg-desktop-portal ScreenCast + PipeWire)

## Build

Requires Qt 6, CMake 3.16+, and X11 development headers.

```sh
sudo apt install cmake qt6-base-dev libx11-dev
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

X11 is used when no Wayland session is detected.
