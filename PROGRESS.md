# ZLoomlit Progress Handoff

## Git & PR State
- **Branch**: `feat/complete-roadmap`
- **Last committed HEAD**: `30436b4` — `Implement annotations, live zoom, snip, screen recording, and Wayland portal`
- **Pull Request**: https://github.com/patchon-t/ZLoomlit/pull/3 (open against `main`)

## Completed & Committed (`30436b4`)
All roadmap items from `README.md` were implemented and verified with `ctest --test-dir build --output-on-failure` (`3/3` tests passing: `zoommath`, `annotation`, `features`):
- `src/AnnotationModel.{h,cpp}` + `src/ZoomOverlay.{h,cpp}`: Draw (`Ctrl+2` or left-click in zoom) and typing (`T`) annotations, shapes, colors, undo (`Ctrl+Z`), clear (`E`), whiteboard/blackboard (`W`/`K`).
- `src/LiveZoomOverlay.{h,cpp}` + `ZoomMath::lensRect`: Floating click-through live magnifier (`Ctrl+4`).
- `src/SnipOverlay.{h,cpp}` + `ZoomMath::normalizedSelection`: Region snip (`Ctrl+3`) to clipboard (`Enter`/`Ctrl+C`) or PNG (`S`).
- `src/ScreenRecorder.{h,cpp}`: `ffmpeg` (`x11grab`) screen recording (`Ctrl+5`) to `~/Videos/ZLoomlit_*.mp4`.
- `src/PortalBackend.{h,cpp}`: Wayland `xdg-desktop-portal` (`Screenshot`, `ScreenCast`, `GlobalShortcuts`) via `Qt6::DBus`.
- `tests/ZoomMathTest.cpp`, `tests/AnnotationTest.cpp`, `tests/FeaturesTest.cpp`.

## Uncommitted Local Edits
Work in progress for the user's request to cover panels in true fullscreen, remove WM pop-up animations, and make ZLoomlit a permanent/autostart app:
- `src/ZoomOverlay.h`, `src/ZoomOverlay.cpp`: Switched window flags from `Qt::Tool` to `Qt::BypassWindowManagerHint`, added `showEvent`/`hideEvent` with `grabKeyboard()`/`releaseKeyboard()` and `Qt::StrongFocus`.
- `src/SnipOverlay.h`, `src/SnipOverlay.cpp`: Same `Qt::BypassWindowManagerHint` + `grabKeyboard()`/`releaseKeyboard()` changes.
- `src/LiveZoomOverlay.cpp`: Switched `Qt::Tool` to `Qt::BypassWindowManagerHint`.
- `src/TrayController.h`, `src/TrayController.cpp`: Added checkable **Start on login** menu action writing/removing `~/.config/autostart/zloomlit.desktop` (`autostartFilePath()`, `isAutostartEnabled()`, `setAutostartEnabled()`, `buildDesktopEntry()`).
- `src/main.cpp`: Added single-instance `QLockFile` guard (`zloomlit.lock` in `RuntimeLocation`).
- `CMakeLists.txt` and `data/zloomlit.desktop`: Added install rules for the executable and applications menu entry.

These edits build successfully and all three existing tests pass (`ctest --test-dir build --output-on-failure`). `git diff --check` is clean.

## Remaining Next Steps
1. Test fullscreen overlay behavior in a desktop session (panel coverage, no pop-up animation, keyboard focus via `grabKeyboard()`).
2. Optionally install locally and enable **Start on login** from the tray menu.
3. Commit and push updates to `feat/complete-roadmap` (PR #3).
