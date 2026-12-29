#!/bin/bash
# Drags grooves from Bedre into REAPER with a real mouse pointer, on a screen nobody sees. Linux only; Bedre must be installed.
#   tests/reaper.sh <folder with the reaper program> <folder for results>
# Needs: apt install xvfb openbox xdotool imagemagick libgtk-3-0 python3-numpy. Uses a home folder of its own, so your REAPER settings are safe.
set -u
R=$(cd "$1" && pwd)/reaper; mkdir -p "$2"; export BEDRE_DIR=$(cd "$2" && pwd) DISPLAY=:78; here=$(cd "$(dirname "$0")" && pwd)
H=$(mktemp -d); mkdir -p "$H/.config/REAPER/Scripts" "$H/.vst3"; cp -R "$HOME/.vst3/Bedre.vst3" "$H/.vst3/"; export HOME=$H XDG_CONFIG_HOME=$H/.config
cp "$here/reaper.lua" "$H/.config/REAPER/Scripts/__startup.lua"; printf '[REAPER]\nverchk=0\n' > "$H/.config/REAPER/reaper.ini"
cd "$BEDRE_DIR"; rm -f log.txt played.wav ./*.png
Xvfb :78 -screen 0 1700x1500x24 > /dev/null 2>&1 & P=$!; sleep 1; openbox > /dev/null 2>&1 & P="$P $!"; "$R" -nosplash -new > reaper.txt 2>&1 & P="$P $!"
trap 'kill -9 $P; wait 2> /dev/null; rm -rf "$H"' EXIT
waitfor() { for _ in $(seq 60); do grep -qE "$1|FAIL" log.txt 2> /dev/null && return; sleep .5; done; echo "FAIL waited for: $1" >> log.txt; }
giveup() { echo "FAIL $1"; cat log.txt; tail -20 reaper.txt; import -window root end.png; exit 1; }
waitfor ready; grep -q "^ready" log.txt || giveup "REAPER did not start"; sleep 3
for n in 'About REAPER' 'Error opening'; do for w in $(xdotool search --name "$n"); do xdotool windowclose "$w"; done; done; sleep 1
xdotool windowmove "$(xdotool search --onlyvisible --name 'EVALUATION' | head -1)" 20 20
F=$(xdotool search --onlyvisible --name 'VST3i: Bedre' | head -1); [ -n "$F" ] || giveup "no Bedre window"; xdotool windowmove "$F" 20 830; sleep 1; eval "$(xdotool getwindowgeometry --shell "$F" | sed 's/^/W_/')"
click() { xdotool mousemove $((W_X + $1)) $((W_Y + $2)); sleep .3; xdotool click 1; sleep .7; }
drag() { local a=$((W_X + $1)) b=$((W_Y + $2)); xdotool mousemove $a $b; sleep .2; xdotool mousedown 1
  for i in $(seq 10); do xdotool mousemove $((a + ($3 - a) * i / 10)) $((b + ($4 - b) * i / 10)); sleep .08; done; sleep .4; xdotool mouseup 1; }
drag 200 480 400 180; waitfor rendered; import -window root midi.png
click 1036 40; click 706 256; click 1039 190 # Settings, drag as audio, close
drag 446 480 700 350; waitfor 'dropped audio'; sleep 1
kill -0 "${P##* }" 2> /dev/null || echo "FAIL REAPER is gone" >> log.txt
import -window root end.png; cat log.txt
python3 - <<'P' || exit 1
import numpy, struct, sys
b = open("played.wav", "rb").read(); i = b.index(b"data"); a = numpy.frombuffer(b[i + 8:i + 8 + struct.unpack("<I", b[i + 4:i + 8])[0] // 4 * 4], "<f4")
print("REAPER played Bedre at a peak of %.2f" % abs(a).max()); sys.exit(not .05 < abs(a).max() < 2)
P
! grep -q FAIL log.txt && grep -q 'dropped midi, 18 notes' log.txt && grep -q 'dropped audio.*Bedre Sad Chorus 1' log.txt && echo "ok   dragging works"
