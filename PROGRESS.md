# ZLoomlit Progress Handoff

## Git & PR State
- **Branch**: `feat/complete-roadmap`
- **Base implementation**: `30436b4` — `Implement annotations, live zoom, snip, screen recording, and Wayland portal`
- **PR #3**: merged into `main`
- **PR #4**: https://github.com/patchon-t/ZLoomlit/pull/4 (open against `main`)

## Completed & Committed (`30436b4`)
All roadmap items from `README.md` were implemented and verified with `ctest --test-dir build --output-on-failure` (`3/3` tests passing: `zoommath`, `annotation`, `features`):
- `src/AnnotationModel.{h,cpp}` + `src/ZoomOverlay.{h,cpp}`: Draw (`Ctrl+2` or left-click in zoom) and typing (`T`) annotations, shapes, colors, undo (`Ctrl+Z`), clear (`E`), whiteboard/blackboard (`W`/`K`).
- `src/LiveZoomOverlay.{h,cpp}` + `ZoomMath::lensRect`: Floating click-through live magnifier (`Ctrl+4`).
- `src/SnipOverlay.{h,cpp}` + `ZoomMath::normalizedSelection`: Region snip (`Ctrl+3`) to clipboard (`Enter`/`Ctrl+C`) or PNG (`S`).
- `src/ScreenRecorder.{h,cpp}`: `ffmpeg` (`x11grab`) screen recording (`Ctrl+5`) to `~/Videos/ZLoomlit_*.mp4`.
- `src/PortalBackend.{h,cpp}`: Wayland `xdg-desktop-portal` (`Screenshot`, `ScreenCast`, `GlobalShortcuts`) via `Qt6::DBus`.
- `tests/ZoomMathTest.cpp`, `tests/AnnotationTest.cpp`, `tests/FeaturesTest.cpp`.

## PR #4 Contents
- True fullscreen for static zoom and snip: both overlays request fullscreen through the window manager so fullscreen state can cover panels.
- Keyboard capture for the fullscreen overlays.
- **Start on login**, a single-instance lock, and CMake installation with an applications menu entry.
- Build and all three tests passed before the latest fullscreen adjustment. Rebuild and rerun tests after that adjustment.

## Remaining Next Steps
1. Rebuild and rerun tests after the latest fullscreen adjustment.
2. Test panel coverage and keyboard focus in a desktop session. The current environment cannot connect to its X display, so this visual check remains outstanding.
3. Optionally install locally and enable **Start on login** from the tray menu.
