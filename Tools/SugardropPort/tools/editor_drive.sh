#!/bin/bash
# Drive the stock Overgrowth editor under Xvfb :77 through the acceptance checks:
#   select all -> translate -> rotate -> scale -> save level XML -> report.
# Usage: editor_drive.sh <level.xml> <save_name>
#
# Findings that shape this script (see plans/09_editmode_acceptance.md):
#  * ImGui text input works only because the engine now calls SDL_StartTextInput
#    at window creation (og/Source/Graphics/graphics.cpp).
#  * The spawner lists only <Item> entries of *active* mods. Local mods default to
#    inactive; activate via ~/.local/share/Overgrowth/modconfig.xml:
#      <ModInstance id="sugardrop-saga" activated="true" modsource="local" version="1.0.0"/>
#  * Under llvmpipe the frame rate is low. A drag that is faster than ~1 frame is a
#    no-op: translate/rotate/scale all need stepped mouse moves with ~1.1 s dwells.
#  * t / r / e must be HELD (keydown) through the whole drag; tapping them does
#    nothing.
#  * Selection: ctrl+a (select all) or a double-click (< 300 ms between clicks, see
#    Mouse::MouseDownEvent). A single click does NOT select.
#  * ctrl+s: the first save of a loaded level opens the GTK "Save File" dialog and
#    writes a new file; after that ctrl+s saves IN PLACE (overwrite, old copy moved
#    to Data/backup/<name>N).
set -u
LEVEL="${1:-sugardrop_meadow_engine.xml}"
SAVE_NAME="${2:-sugardrop_meadow_accept}"
ROOT="${OG_ROOT:-$(cd "$(dirname "$0")/../../../.." && pwd)}"   # repo root (contains og/, sdlop/, sysroot/)
OG="$ROOT/out/og/Overgrowth.bin.x86_64"
SHOTS="$ROOT/shots"
mkdir -p "$SHOTS"
export DISPLAY=:77
export LD_LIBRARY_PATH="$ROOT/sysroot/usr/lib/x86_64-linux-gnu:$ROOT/sysroot/lib/x86_64-linux-gnu"
WRITE_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/Overgrowth/Data"

if ! pgrep -x Xvfb >/dev/null; then
    setsid nohup Xvfb :77 -screen 0 1280x720x24 -ac >/tmp/xvfb77.log 2>&1 &
    sleep 2
fi

# kill any previous engine instance (match the process comm, never our own shell)
for pid in $(ps -eo pid=,comm= | awk '$2 ~ /^Overgrowth\.bin/ {print $1}'); do
    kill "$pid" 2>/dev/null
done
sleep 1
if ps -eo comm= | grep -q "^Overgrowth"; then echo "still running"; fi

cd "$ROOT/og" || exit 1
setsid "$OG" --no-dialogues --clear-log -l "$LEVEL" > /tmp/editor_drive.log 2>&1 &
sleep 70

W=$(xdotool search --name "^Overgrowth$" | head -1)
if [ -z "${W:-}" ]; then echo "FAIL: no Overgrowth window"; tail -5 /tmp/editor_drive.log; exit 1; fi
xdotool windowfocus "$W"
sleep 0.5
import -display :77 -window root "$SHOTS/accept_0_loaded.png"

# select everything (ctrl+a needs a prior click in the viewport)
xdotool mousemove 640 400 click 1; sleep 0.5
xdotool key q; sleep 0.4
xdotool key ctrl+a; sleep 1.0
import -display :77 -window root "$SHOTS/accept_1_selected.png"

# translate (hold T): slow stepped drag, ~1.1 s dwell per step
xdotool keydown t; sleep 0.5
xdotool mousemove 640 300; sleep 0.4
xdotool mousedown 1; sleep 0.5
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 25)) 300; sleep 1.1; done
sleep 0.4; xdotool mouseup 1; sleep 0.5; xdotool keyup t; sleep 1.2

# rotate (hold R): slow stepped drag
xdotool keydown r; sleep 0.5
xdotool mousemove 640 300; sleep 0.4
xdotool mousedown 1; sleep 0.5
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 12)) $((300 + i * 8)); sleep 1.0; done
sleep 0.4; xdotool mouseup 1; sleep 0.5; xdotool keyup r; sleep 1.2

# scale (hold E): slow stepped drag
xdotool keydown e; sleep 0.5
xdotool mousemove 640 300; sleep 0.4
xdotool mousedown 1; sleep 0.5
for i in 1 2 3 4 5 6; do xdotool mousemove $((640 + i * 20)) $((300 + i * 8)); sleep 1.1; done
sleep 0.4; xdotool mouseup 1; sleep 0.5; xdotool keyup e; sleep 1.2

import -display :77 -window root "$SHOTS/accept_2_transformed.png"

# save (ctrl+s: GTK "Save File" dialog on the first save of the level)
xdotool keydown ctrl; sleep 0.15; xdotool key s; sleep 0.15; xdotool keyup ctrl
DW=""
for i in 1 2 3 4 5 6 7 8; do sleep 1; DW=$(xdotool search --name "^Save File$" | head -1); [ -n "$DW" ] && break; done
if [ -z "${DW:-}" ]; then
    echo "WARN: save dialog did not open (ctrl+s may have saved in place)"
else
    xdotool windowfocus "$DW"; sleep 0.4
    xdotool mousemove --window "$DW" 400 22 click 1; sleep 0.4
    xdotool type --window "$DW" --delay 80 "$SAVE_NAME"; sleep 0.5
    xdotool key --window "$DW" Return; sleep 3
fi
import -display :77 -window root "$SHOTS/accept_3_after_save.png"
ls -la "$WRITE_DIR/$SAVE_NAME" 2>/dev/null || echo "FAIL: saved level not found"

# report transform counts vs the source level
python3 - "$ROOT/og/Data/Levels/$LEVEL" "$WRITE_DIR/$SAVE_NAME" <<'EOF'
import re, sys
def objs(p):
    s = open(p).read()
    return [dict(re.findall(r'(\w+)="([^"]*)"', m)) for m in re.findall(r'<EnvObject\b([^>]*)>', s)]
try:
    S = objs(sys.argv[1]); E = objs(sys.argv[2])
except OSError as e:
    print("compare skipped:", e); raise SystemExit
def tf(d): return tuple(float(d[k]) for k in ('t0', 't1', 't2'))
def rot(d): return (d.get('q1'), d.get('q3'))
def sc(d): return tuple(float(d[k]) for k in ('s0', 's1', 's2'))
spos = {tf(d) for d in S}; srot = {rot(d) for d in S}; ssc = {sc(d) for d in S}
nt = sum(1 for e in E if tf(e) not in spos)
nr = sum(1 for e in E if rot(e) not in srot)
ns = sum(1 for e in E if sc(e) not in ssc)
print(f"objects: source={len(S)} saved={len(E)} translated={nt} rotated={nr} scaled={ns}")
EOF

# tidy up
for pid in $(ps -eo pid=,comm= | awk '$2 ~ /^Overgrowth\.bin/ {print $1}'); do kill "$pid" 2>/dev/null; done
echo "editor_drive done"
