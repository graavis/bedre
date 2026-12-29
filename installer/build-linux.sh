#!/bin/bash
# Builds Bedre for Linux and makes "Bedre 1.0.0 Linux.tar.gz" in dist/. Build on Ubuntu 22.04: the result runs there and on anything newer.
# Needs: apt install g++ cmake ninja-build pkg-config libasound2-dev libcurl4-openssl-dev libfontconfig1-dev libfreetype-dev libx11-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Bedre VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build build-linux --target Bedre_VST3 ${TARGETS:-}
T=$(mktemp -d); N="Bedre-$V-Linux"; mkdir -p "$T/$N" dist
cp -R build-linux/Bedre_artefacts/Release/VST3/Bedre.vst3 "$T/$N/"; S="$T/$N/Bedre.vst3/Contents/x86_64-linux/Bedre.so"; strip "$S"
install -m 755 installer/linux/install.sh "$T/$N/"; sed "s/@VERSION@/$V/" installer/linux/README.txt > "$T/$N/README.txt"; cp installer/CREDITS.txt "$T/$N/"; cp LICENSE "$T/$N/LICENSE.txt"
tar -C "$T" --mode=go-w --owner=0 --group=0 --sort=name -czf "dist/Bedre $V Linux.tar.gz" "$N"
G=$(objdump -T "$S" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1); echo "needs $G or later, and:$(objdump -p "$S" | awk '/NEEDED/{printf " " $2}')"; echo "shows: $(nm -D --defined-only "$S" | awk '{printf $3 " "}')"
rm -rf "$T"; ls -la dist
