#pragma once

#include <QPixmap>
#include <functional>

class QScreen;

// Freezes `screen` and calls `done` with its image. Asynchronous on Wayland
// (portal round trip), immediate on X11. `done` gets a null pixmap on failure.
void captureScreen(QScreen *screen, std::function<void(QPixmap)> done);
