#!/bin/bash
# Record a screen-capture video of the stock Overgrowth level editor (Edit Mode)
# driving the Sugardrop Saga "Sugarplum Courtyard" level under Xvfb :77:
#   load level -> select all -> translate (hold T) -> rotate (hold R)
#   -> scale (hold E) -> save (ctrl+s, GTK Save File dialog).
# Output: <shots>/editmode_courtyard_demo.mp4
#
# Recipes encoded here are the ones verified in plans/09_editmode_acceptance.md:
#  * select with ctrl+a after a click in the viewport (a single click does not select)
#  * translate / rotate / scale are drags with the key HELD (keydown), stepped
#    mouse moves with >= 1.1 s dwell (llvmpipe is slow; faster drags are no-ops)
#  * ctrl+s opens the GTK "Save File" dialog on first save of a loaded level
set -u
LEVEL="${1:-sugardrop_courtyard_engine.xml}"
SAVE_NAME="${2:-sugardrop_courtyard_edit}"
OUT="${3:-$ROOT/shots/editmode_courtyard_demo.mp4}"
ROOT="${OG_ROOT:-$(cd "$(dirname "$0")/../../../.." && pwd)}"   # repo root (contains og/, sdlop/, sysroot/)
OG="$ROOT/out/og/Overgrowth.bin.x86_64"
WRITE_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/Overgrowth/Data"
FF="$(python3 -c 'import imageio_ffmpeg; print(imageio_ffmpeg.get_ffmpeg_exe())')"

mkdir -p "$(dirname "$OUT")"
export DISPLAY=:77
export LD_LIBRARY_PATH="$ROOT/sysroot/usr/lib/x86_64-linux-gnu:$ROOT/sysroot/lib/x86_64-linux-gnu"

if ! pgrep -x Xvfb >/dev/null; then
    setsid nohup Xvfb :77 -screen 0 1280x720x24 -ac >/tmp/xvfb77.log 2>&1 &
    sleep 2
fi

# stop any previous engine instance (match the process comm, never our own shell)
for pid in $(ps -eo pid=,comm= | awk '$2 ~ /^Overgrowth\.bin/ {print $1}'); do
    kill "$pid" 2>/dev/null
done
sleep 1

cd "$ROOT/og" || exit 1
setsid "$OG" --no-dialogues --clear-log -l "$LEVEL" > /tmp/editor_video.log 2>&1 &

# wait for the editor window
W=""
for i in $(seq 1 90); do
    sleep 1
    W=$(xdotool search --name "^Overgrowth$" 2>/dev/null | head -1)
    [ -n "$W" ] && break
done
if [ -z "${W:-}" ]; then echo "FAIL: no Overgrowth window"; tail -5 /tmp/editor_video.log; exit 1; fi
echo "window $W up after ${i}s; letting the level settle..."
sleep 14

# --- start recording -------------------------------------------------------
"$FF" -hide_banner -loglevel error -f x11grab -framerate 10 -video_size 1280x720 \
      -i :77 -c:v libx264 -preset ultrafast -crf 26 -pix_fmt yuv420p \
      -movflags +faststart -y "$OUT" > /tmp/editor_video_ff.log 2>&1 &
FFPID=$!
sleep 2

xdotool windowfocus "$W"; sleep 1.0
xdotool mousemove 640 400; sleep 0.4

# 1) select all (ctrl+a)
xdotool click 1; sleep 0.5
xdotool key q; sleep 0.5
xdotool key ctrl+a; sleep 2.0

# 2) translate (hold T): slow stepped drag
xdotool keydown t; sleep 1.0
xdotool mousemove 640 300; sleep 0.5
xdotool mousedown 1; sleep 0.6
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 25)) 300; sleep 1.1; done
sleep 0.5; xdotool mouseup 1; sleep 0.5; xdotool keyup t; sleep 1.5

# 3) rotate (hold R): slow stepped drag
xdotool keydown r; sleep 1.0
xdotool mousemove 640 300; sleep 0.5
xdotool mousedown 1; sleep 0.6
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 12)) $((300 + i * 8)); sleep 1.1; done
sleep 0.5; xdotool mouseup 1; sleep 0.5; xdotool keyup r; sleep 1.5

# 4) scale (hold E): slow stepped drag
xdotool keydown e; sleep 1.0
xdotool mousemove 640 300; sleep 0.5
xdotool mousedown 1; sleep 0.6
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 20)) $((300 + i * 8)); sleep 1.1; done
sleep 0.5; xdotool mouseup 1; sleep 0.5; xdotool keyup e; sleep 2.0

# 5) save (ctrl+s -> GTK Save File dialog)
xdotool keydown ctrl; sleep 0.15; xdotool key s; sleep 0.15; xdotool keyup ctrl
DW=""
for i in 1 2 3 4 5 6 7 8; do sleep 1; DW=$(xdotool search --name "^Save File$" | head -1); [ -n "$DW" ] && break; done
if [ -n "${DW:-}" ]; then
    echo "save dialog $DW"
    xdotool windowfocus "$DW"; sleep 1.0
    xdotool mousemove --window "$DW" 400 22 click 1; sleep 0.6
    xdotool type --window "$DW" --delay 90 "$SAVE_NAME"; sleep 1.0
    xdotool key --window "$DW" Return; sleep 4.0
else
    echo "WARN: save dialog did not open (ctrl+s may have saved in place)"
    sleep 2
fi
sleep 1.5

# --- stop recording --------------------------------------------------------
kill -INT "$FFPID" 2>/dev/null
wait "$FFPID" 2>/dev/null
sleep 1

echo "--- results ---"
ls -la "$OUT" 2>/dev/null || echo "FAIL: video missing"
ls -la "$WRITE_DIR/$SAVE_NAME" 2>/dev/null || echo "FAIL: saved level not found"

for pid in $(ps -eo pid=,comm= | awk '$2 ~ /^Overgrowth\.bin/ {print $1}'); do
    kill "$pid" 2>/dev/null
done
echo "editor_video done"
