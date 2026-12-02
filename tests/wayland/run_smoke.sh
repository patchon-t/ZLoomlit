#!/bin/sh
# Smoke test: headless Weston + mock portal + ZLoomlit. Run from repo root.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
RT="${XDG_RUNTIME_DIR:-/tmp/zl-xdg}"
mkdir -p "$RT" && chmod 700 "$RT"
export XDG_RUNTIME_DIR="$RT"
export WAYLAND_DISPLAY=zl-test
export PORTAL_MOCK_LOG="$RT/portal.log"
rm -f "$PORTAL_MOCK_LOG"

# Test desktop image: the portal would normally return this.
convert -size 1280x720 xc:navy -fill white -draw "circle 320,180 320,230" \
  -fill yellow -draw "rectangle 800,400 900,500" "$RT/desktop.png"
export PORTAL_MOCK_SCREENSHOT="file://$RT/desktop.png"

weston --backend=headless --renderer=pixman --socket="$WAYLAND_DISPLAY" --width=1280 --height=720 \
  --idle-time=0 >"$RT/weston.log" 2>&1 &
WESTON=$!
sleep 3

dbus-run-session -- sh -c "
  python3 '$ROOT/tests/wayland/portal_mock.py' >'$RT/mock.log' 2>&1 &
  sleep 2
  ZLOOMLIT_DUMP_OVERLAY="$RT/overlay.png" QT_QPA_PLATFORM=wayland '$ROOT/build/zloomlit' >'$RT/app.log' 2>&1 &
  APP=\$!
  sleep 3
  dbus-send --session --type=method_call --dest=org.freedesktop.portal.Desktop \
    /org/freedesktop/portal/desktop org.zloomlit.Test.Trigger string:static-zoom
  sleep 3
  dbus-send --session --type=method_call --dest=org.freedesktop.portal.Desktop \
    /org/freedesktop/portal/desktop org.zloomlit.Test.Trigger string:draw
  sleep 3
  if kill -0 \$APP 2>/dev/null; then echo 'APP_ALIVE'; else echo 'APP_DEAD'; fi
  kill \$APP 2>/dev/null || true
"
kill $WESTON 2>/dev/null || true
echo "--- portal log ---"; cat "$PORTAL_MOCK_LOG"
echo "--- app log ---"; cat "$RT/app.log"
