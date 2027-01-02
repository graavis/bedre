#!/bin/bash
# Updates Bedre on Mac or Linux from an older installer to a new one, with old copies lying around, and checks that only the new one is left
# and that a song, the settings and the presets survive. For a build machine: it changes the Bedre that is installed.
#   tests/update.sh <BedreHost> <old .pkg or Linux.tar.gz> <new one> [folder with the reaper program]
set -u
host=$(realpath "$1") old=$(realpath "$2") new=$(realpath "$3") reaper=${4:+$(realpath "$4")}; here=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d); bad=0
ok() { if [ "$1" = 0 ]; then echo "ok    $2"; else echo "FAIL  $2"; bad=1; fi; }
if [ "$(uname)" = Darwin ]; then
  L=~/Library sys=/Library/Audio/Plug-Ins mine=~/Library/Audio/Plug-Ins; kinds="Components/Bedre.component VST3/Bedre.vst3"; presets=$L/Audio/Presets; settings="$L/Application Support/Bedre"
  setup() { sudo installer -pkg "$1" -target / > /dev/null; }
  all() { { find /Library/Audio/Plug-Ins/ ~/Library/Audio/Plug-Ins/ \( -name '*.component' -o -name '*.vst3' \) -prune -print; find /Applications/ ~/Applications/ -maxdepth 3 -name '*.app' -prune -print; } 2>/dev/null | while read -r f; do [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$f/Contents/Info.plist" 2>/dev/null)" = lv.bedre.drums ] && echo "$f" | sed 's|//|/|'; done | sort; }
  only="/Applications/Bedre.app
$sys/Components/Bedre.component
$sys/VST3/Bedre.vst3"
else
  sys=~/.vst3 mine=~/.vst3; kinds=Bedre.vst3; presets=~/.vst3/presets; settings=${XDG_CONFIG_HOME:-$HOME/.config}/Bedre; only=$sys/Bedre.vst3
  setup() { mkdir "$T/u"; tar -xzf "$1" -C "$T/u"; "$T"/u/*/install.sh; local r=$?; rm -rf "$T/u"; return $r; }
  all() { find ~/.vst3/ /usr/lib/vst3/ /usr/local/lib/vst3/ -name '?*.vst3' -prune -print 2>/dev/null | while read -r f; do grep -qs BdreBed1 "$f"/Contents/*/*.so && echo "$f"; done | sort; }
fi
setup "$old"; ok $? "the old version installs"
if [ "$(uname)" = Darwin ]; then killall -9 AudioComponentRegistrar 2> /dev/null; for _ in $(seq 20); do auval -a 2> /dev/null | grep -q 'aumu Bed1 Bdre' && break; sleep 2; done; auval -a 2> /dev/null | grep Bdre; fi # macOS needs a moment to notice a new Audio Unit
for k in $kinds; do "$host" save "$sys/$k" "$T/${k##*.}"; ok $? "a song saved with the old $k"; done
[ -z "$reaper" ] || { "$here/reaper-song.sh" "$reaper" "$T/song" save; ok $? "a REAPER song saved with the old version"; }
# old copies in other places, under other names, and things that must stay
for k in $kinds; do d=$mine/$(dirname "$k") e=${k##*.}; mkdir -p "$d/Dāvis" "$d/Bedre"; cp -R "$sys/$k" "$d/Dāvis/drums one.$e"; cp -R "$sys/$k" "$d/Bedre/"; [ "$d/$(basename "$k")" -ef "$sys/$k" ] || cp -R "$sys/$k" "$d/"
  cp -R "$sys/$k" "$d/Another.$e"; if [ "$(uname)" = Darwin ]; then /usr/libexec/PlistBuddy -c 'Set :CFBundleIdentifier lv.bedre.other' "$d/Another.$e/Contents/Info.plist"; else sed -i 's/BdreBed1/BdreBedX/g' "$d/Another.$e"/Contents/*/*.so; fi; done
if [ "$(uname)" = Darwin ]; then mkdir -p ~/Applications; cp -R /Applications/Bedre.app ~/Applications/; else sudo mkdir -p /usr/lib/vst3; sudo cp -R "$sys/Bedre.vst3" /usr/lib/vst3/; sudo chmod -R a+rwX /usr/lib/vst3; fi
mkdir -p "$presets/Bedre/Bedre/Mine" "$presets/internetadraugi/Bedre" "$settings" ~/Music/Bedre/Sounds; echo one > "$presets/Bedre/Bedre/Mine/loud.preset"; echo two > "$presets/Bedre/Bedre/same.preset"; echo newer > "$presets/internetadraugi/Bedre/same.preset"; echo mine > "$settings/keep.txt"; echo mine > ~/Music/Bedre/Sounds/keep.txt
[ -f "$settings/Bedre.settings" ] || printf '<?xml version="1.0" encoding="UTF-8"?>\n\n<PROPERTIES>\n</PROPERTIES>\n' > "$settings/Bedre.settings"
for f in "$settings"/*.settings; do { grep -v presetsCopied "$f" > "$T/s"; sed 's|</PROPERTIES>|<VALUE name="marker" val="kept"/></PROPERTIES>|' "$T/s" > "$f"; }; done
echo "before:"; all
setup "$new"; ok $? "the new version installs over it"
echo "after:"; all; [ "$(all)" = "$only" ]; ok $? "only the new one is left"
for k in $kinds; do "$host" open "$sys/$k" "$T/${k##*.}"; ok $? "the old song opens in the new $k"; [ -e "$mine/$(dirname "$k")/Another.${k##*.}" ]; ok $? "another plugin is untouched"; done
if [ "$(uname)" = Darwin ]; then
  [ "$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:name' "$sys/Components/Bedre.component/Contents/Info.plist")" = "internetadraugi: Bedre" ]; ok $? "the maker name is right in the Audio Unit"
  auval -a 2> /dev/null | grep Bdre; auval -a 2> /dev/null | grep -q 'aumu Bed1 Bdre.*internetadraugi: Bedre'; ok $? "and macOS lists it under that name"
fi
V=$(find "$sys/" -path '*Bedre.vst3' -prune -print | head -1); "$host" names "$V" internetadraugi; ok $? "the maker name is right everywhere in the VST3"
[ -z "$reaper" ] || { "$here/reaper-song.sh" "$reaper" "$T/song" open; ok $? "the old REAPER song opens"; }
[ "$(cat "$presets/internetadraugi/Bedre/Mine/loud.preset" "$presets/internetadraugi/Bedre/same.preset" "$presets/Bedre/Bedre/Mine/loud.preset" "$settings/keep.txt" ~/Music/Bedre/Sounds/keep.txt | tr '\n' ' ')" = "one newer one mine mine " ]; ok $? "presets, settings and sounds are still there"
grep -qs 'name="marker" val="kept"' "$settings"/*.settings; ok $? "the settings file is still in use"
for k in $kinds; do rm -rf "$mine/$(dirname "$k")/Another.${k##*.}" "$mine/$(dirname "$k")/Dāvis"; done; rm -rf "$T"
[ $bad = 0 ] && echo "ok   updating works"; exit $bad
