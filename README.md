# ZLoomlit

Zoom-Lit for Linux: a ZoomIt-style screen zoom tool for the Linux desktop.
Port of [microsoft/ZoomitForMac](https://github.com/microsoft/ZoomitForMac) (MIT).

## Status

- [x] Tray icon and menu
- [x] Static zoom (Ctrl+1) on X11: frozen screenshot, zoom with wheel or Up/Down, pan with mouse, exit with Esc or right click
- [ ] Draw / typing annotations
- [ ] Live zoom
- [ ] Snip to clipboard / file
- [ ] Screen recording
- [ ] Wayland (xdg-desktop-portal ScreenCast + GlobalShortcuts)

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

## Notes

Global hotkeys and screen capture use X11 APIs, so run in an X11 session.
On Plasma Wayland, log in to "Plasma (X11)" for now.
