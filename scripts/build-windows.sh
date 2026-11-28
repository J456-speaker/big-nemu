#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scripts/deps.sh >/dev/null
mkdir -p build-deps
bash scripts/_mgba.sh build-deps/mgba-win -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw.cmake
# SDL3 estático: todo queda dentro de Emulador.exe, sin DLL aparte
if [ ! -f build-deps/sdl-win-static/inst/lib/libSDL3.a ]; then
  cmake -S third_party/SDL3-src -B build-deps/sdl-win-static -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw.cmake -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX=$PWD/build-deps/sdl-win-static/inst > build-deps/sdl-win-static.log 2>&1
  ninja -C build-deps/sdl-win-static install >> build-deps/sdl-win-static.log 2>&1
fi
cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw.cmake -DMGBA_BUILD=$PWD/build-deps/mgba-win -DCMAKE_PREFIX_PATH=$PWD/build-deps/sdl-win-static/inst -DPRUEBAS=OFF > build-windows.log 2>&1 || { tail -30 build-windows.log; exit 1; }
ninja -C build-windows >> build-windows.log 2>&1 || { grep -E "error|Error" -A3 build-windows.log | head -60; exit 1; }
bash scripts/nucleos.sh windows build-windows/Nucleos > /dev/null
echo "windows ok"
