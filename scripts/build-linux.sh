#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scripts/deps.sh >/dev/null
mkdir -p build-deps
bash scripts/_mgba.sh build-deps/mgba-linux
if [ ! -f build-deps/sdl-linux/inst/lib/libSDL3.so ] && [ ! -f build-deps/sdl-linux/inst/lib64/libSDL3.so ]; then
  cmake -S third_party/SDL3-src -B build-deps/sdl-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_X11_XTEST=OFF -DSDL_UNIX_CONSOLE_BUILD=OFF -DCMAKE_INSTALL_PREFIX=$PWD/build-deps/sdl-linux/inst > build-deps/sdl-linux.log 2>&1
  ninja -C build-deps/sdl-linux install >> build-deps/sdl-linux.log 2>&1
fi
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DMGBA_BUILD=$PWD/build-deps/mgba-linux -DCMAKE_PREFIX_PATH=$PWD/build-deps/sdl-linux/inst > build-linux.log 2>&1 || { tail -30 build-linux.log; exit 1; }
ninja -C build-linux >> build-linux.log 2>&1 || { grep -E "error|Error" -A3 build-linux.log | head -60; exit 1; }
bash scripts/nucleos.sh linux build-linux/Nucleos > /dev/null
echo "linux ok"
