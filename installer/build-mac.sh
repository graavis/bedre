#!/bin/bash
# Builds Bedre for Mac and makes "Bedre 1.0.0.pkg" in dist/. Needs the Command Line Tools (or Xcode), cmake and an internet connection the first time.
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Bedre VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build build-mac --config Release --parallel "$(sysctl -n hw.ncpu)" --target Bedre_All
A=build-mac/Bedre_artefacts/Release
R=$(mktemp -d); S=$(mktemp -d); mkdir -p dist
for f in "$A/AU/Bedre.component" "$A/VST3/Bedre.vst3" "$A/Standalone/Bedre.app"; do codesign --force --deep --sign - "$f"; codesign --verify --strict "$f"; done
part() { mkdir -p "$R/$1$3"; ditto "$2" "$R/$1$3/$(basename "$2")"; pkgbuild --quiet --analyze --root "$R/$1" "$R/$1.plist"; plutil -replace 0.BundleIsRelocatable -bool NO "$R/$1.plist"; mkdir -p "$S/scripts-$1"; sed "s|@NEW@|$3/$(basename "$2")|" installer/mac/postinstall > "$S/scripts-$1/postinstall"; chmod 755 "$S/scripts-$1/postinstall"; pkgbuild --quiet --root "$R/$1" --scripts "$S/scripts-$1" --component-plist "$R/$1.plist" --identifier "lv.bedre.drums.$1" --version "$V" --install-location / "$S/$1.pkg"; }
part au "$A/AU/Bedre.component" /Library/Audio/Plug-Ins/Components
part vst3 "$A/VST3/Bedre.vst3" /Library/Audio/Plug-Ins/VST3
part app "$A/Standalone/Bedre.app" /Applications
mkdir -p "$S/res"; cp installer/welcome.txt installer/CREDITS.txt "$S/res/"
cat > "$S/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>Bedre $V</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
  <welcome file="welcome.txt"/><readme file="CREDITS.txt"/>
  <choices-outline><line choice="au"/><line choice="vst3"/><line choice="app"/></choices-outline>
  <choice id="au" title="Audio Unit" description="For Logic Pro and GarageBand"><pkg-ref id="lv.bedre.drums.au"/></choice>
  <choice id="vst3" title="VST3" description="For Ableton Live, Bitwig, Cubase, Reason and others"><pkg-ref id="lv.bedre.drums.vst3"/></choice>
  <choice id="app" title="Bedre app" description="Plays Bedre without a DAW"><pkg-ref id="lv.bedre.drums.app"/></choice>
  <pkg-ref id="lv.bedre.drums.au" version="$V">au.pkg</pkg-ref><pkg-ref id="lv.bedre.drums.vst3" version="$V">vst3.pkg</pkg-ref><pkg-ref id="lv.bedre.drums.app" version="$V">app.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution "$S/dist.xml" --resources "$S/res" --package-path "$S" "dist/Bedre $V.pkg"
rm -rf "$R" "$S"; ls -la dist
