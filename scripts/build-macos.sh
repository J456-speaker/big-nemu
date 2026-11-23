#!/usr/bin/env bash
# Compila la app universal (Apple Silicon + Intel) en una Mac y arma el .zip.
set -euo pipefail
cd "$(dirname "$0")/.."
bash scripts/deps.sh >/dev/null
# ARQUITECTURAS="arm64;x86_64" arma una app universal; por defecto, solo la de esta Mac (más rápido)
ARQ="-DCMAKE_OSX_ARCHITECTURES=${ARQUITECTURAS:-$(uname -m)} -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"
mkdir -p build-deps
bash scripts/_mgba.sh build-deps/mgba-mac $ARQ || { tail -40 build-deps/mgba-mac.log; exit 1; }
if [ ! -f build-deps/sdl-mac/inst/lib/libSDL3.a ]; then
  cmake -S third_party/SDL3-src -B build-deps/sdl-mac -G Ninja -DCMAKE_BUILD_TYPE=Release $ARQ \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DCMAKE_INSTALL_PREFIX=$PWD/build-deps/sdl-mac/inst > build-deps/sdl-mac.log 2>&1 || { tail -40 build-deps/sdl-mac.log; exit 1; }
  ninja -C build-deps/sdl-mac install >> build-deps/sdl-mac.log 2>&1 || { tail -40 build-deps/sdl-mac.log; exit 1; }
fi
cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Release $ARQ \
  -DMGBA_BUILD=$PWD/build-deps/mgba-mac -DCMAKE_PREFIX_PATH=$PWD/build-deps/sdl-mac/inst
ninja -C build-macos
echo "macos ok"
