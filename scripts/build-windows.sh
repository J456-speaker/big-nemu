#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scripts/deps.sh >/dev/null
mkdir -p build-deps
bash scripts/_mgba.sh build-deps/mgba-win -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw.cmake
cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw.cmake -DMGBA_BUILD=$PWD/build-deps/mgba-win -DCMAKE_PREFIX_PATH=$PWD/third_party/SDL3-mingw -DPRUEBAS=OFF > build-windows.log 2>&1 || { tail -30 build-windows.log; exit 1; }
ninja -C build-windows >> build-windows.log 2>&1 || { grep -E "error|Error" -A3 build-windows.log | head -60; exit 1; }
cp third_party/SDL3-mingw/bin/SDL3.dll build-windows/
echo "windows ok"
