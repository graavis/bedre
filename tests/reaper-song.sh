#!/bin/bash
# Saves a REAPER song with the installed Bedre on a track, or opens that song with a newer Bedre and compares every setting. Linux only.
#   tests/reaper-song.sh <folder with the reaper program> <folder for the song> save|open
set -u
R=$(cd "$1" && pwd)/reaper; mkdir -p "$2"; export BEDRE_DIR=$(cd "$2" && pwd) BEDRE_DO=$3 DISPLAY=:79; here=$(cd "$(dirname "$0")" && pwd); log=$BEDRE_DIR/$3.txt; rm -f "$log"
H=$(mktemp -d); mkdir -p "$H/.config/REAPER/Scripts" "$H/.vst3"; cp -R "$HOME/.vst3/Bedre.vst3" "$H/.vst3/"; export HOME=$H XDG_CONFIG_HOME=$H/.config
cp "$here/reaper-song.lua" "$H/.config/REAPER/Scripts/__startup.lua"; printf '[REAPER]\nverchk=0\n' > "$H/.config/REAPER/reaper.ini"
Xvfb :79 -screen 0 1400x1000x24 > /dev/null 2>&1 & P=$!; sleep 1; openbox > /dev/null 2>&1 & P="$P $!"; "$R" -nosplash -new > /dev/null 2>&1 & P="$P $!"
trap 'kill -9 $P; wait 2> /dev/null; rm -rf "$H"' EXIT
for _ in $(seq 80); do grep -qsE '^(ok|FAIL)' "$log" && break; sleep .5; done
cat "$log"; grep -q '^ok' "$log"
