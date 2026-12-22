#!/usr/bin/env bash
# Linux / WSL, MinGW-w64 (POSIX). The release never includes a test fixture.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
output="$(realpath -m -- "${1:-$root/build/Tini.exe}")"
version=$(python3 "$root/tools/version.py")
cd "$root/windows"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cc=${TINI_CC:-x86_64-w64-mingw32-gcc-posix}
cxx=${TINI_CXX:-x86_64-w64-mingw32-g++-posix}
rc=${TINI_WINDRES:-x86_64-w64-mingw32-windres}
for tool in "$cc" "$cxx" "$rc"; do
  command -v "$tool" >/dev/null || { echo "Eksik derleyici: $tool" >&2; exit 2; }
done
"$rc" --preprocessor="$cc" --preprocessor-arg=-E --preprocessor-arg=-xc \
  --preprocessor-arg=-DRC_INVOKED --codepage=65001 -i tini.rc -O coff -o "$work/assets.o"
"$cxx" -std=c++17 -Os -finput-charset=UTF-8 -Wall -Wextra -municode -mwindows \
  -static -static-libgcc -static-libstdc++ -ffunction-sections -fdata-sections -DUNICODE -D_UNICODE -DNDEBUG \
  -Wl,--no-insert-timestamp,--gc-sections,--nxcompat,--dynamicbase,--high-entropy-va,--subsystem,windows:6.2 \
  -s app.cpp "$work/assets.o" -o "$work/Tini.exe" -liphlpapi -lws2_32 -lbcrypt -lmmdevapi -lole32 \
  -luuid -lwinmm -lavrt -lruntimeobject -lgdi32 -ldwmapi -lgdiplus -luser32 -lshell32
mkdir -p "$(dirname "$output")"
cp "$work/Tini.exe" "$output"
echo "Tını $version · Windows x64 → $output"
