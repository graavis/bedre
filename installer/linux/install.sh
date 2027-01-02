#!/bin/sh
# Installs Bedre for you alone, in ~/.vst3, in place of any Bedre that is already there. No administrator rights needed.
#   ./install.sh            install or update
#   ./install.sh remove     remove (your own sounds and saved kits stay)
set -eu
from=$(cd "$(dirname "$0")" && pwd)/Bedre.vst3; dir=${HOME:?}/.vst3; to=$dir/Bedre.vst3
if [ "${1:-}" = remove ]; then rm -rf "$to"; echo "Bedre is removed."; exit 0; fi
[ "$(uname -m)" = x86_64 ] || { echo "Bedre needs a 64-bit Intel or AMD computer; this one is $(uname -m)."; exit 1; }
[ -f "$from/Contents/x86_64-linux/Bedre.so" ] || { echo "Bedre.vst3 should be next to this script. Unpack the whole download first."; exit 1; }
missing=$(ldd "$from/Contents/x86_64-linux/Bedre.so" 2>&1 | grep 'not found' || true)
[ -z "$missing" ] || { echo "Bedre can't run on this system yet. Missing:"; echo "$missing"; case $missing in *GLIBC*) echo "This Linux is too old: Bedre needs one from about 2022 or later.";; *) echo "Install these with your system's package manager, then run this again.";; esac; exit 1; }
mkdir -p "$dir"; rm -rf "$to.new"; cp -R "$from" "$to.new"; rm -rf "$to"; mv "$to.new" "$to"
echo "Bedre is installed in $to"

# Older copies anywhere else a music app looks. Bedre is known by the plugin ID inside it, not by its file name.
left=0; list=$(mktemp)
find "$dir/" /usr/lib/vst3/ /usr/local/lib/vst3/ -name '?*.vst3' -prune -print 2>/dev/null > "$list" || true
while IFS= read -r old <&3; do
  [ -L "$old" ] || [ ! "$old" -ef "$to" ] || continue
  grep -qs BdreBed1 "$old"/Contents/x86_64-linux/*.so || continue
  if rm -rf "$old" 2>/dev/null; then echo "Removed an older copy: $old"
  elif [ -t 0 ] && command -v sudo >/dev/null && echo "An older copy in $old needs your administrator password to be removed." && sudo rm -rf "$old"; then echo "Removed an older copy: $old"
  else left=1; echo "There is an older copy in $old, and removing it needs administrator rights. Run:  sudo rm -rf '$old'"; fi
done 3< "$list"
rm -f "$list"
echo "Restart your music app. If Bedre is missing there, rescan plug-ins."
exit $left
