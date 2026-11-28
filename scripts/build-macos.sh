#!/usr/bin/env bash
# Compila la app para Mac y arma el .zip. Funciona aunque la carpeta tenga espacios.
set -euo pipefail
cd "$(dirname "$0")/.."
RAIZ="$PWD"
bash scripts/deps.sh >/dev/null
# ARQUITECTURAS="arm64;x86_64" arma una app universal; por defecto, solo la de esta Mac (más rápido)
ARQS="${ARQUITECTURAS:-$(uname -m)}"
ARQ=("-DCMAKE_OSX_ARCHITECTURES=$ARQS" "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0")
mkdir -p build-deps
# Núcleos libretro (mGBA, FCEUmm, Snes9x) para la arquitectura de esta Mac
CMAKE_OSX_ARCHITECTURES="$(uname -m)" bash scripts/nucleos.sh macos build-macos/Nucleos || exit 1
SDL_INST="$RAIZ/build-deps/sdl-mac/inst"
if [ ! -f "$SDL_INST/lib/libSDL3.a" ]; then
  cmake -S third_party/SDL3-src -B build-deps/sdl-mac -G Ninja -DCMAKE_BUILD_TYPE=Release "${ARQ[@]}" \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_X11_XTEST=OFF \
    "-DCMAKE_INSTALL_PREFIX=$SDL_INST" > build-deps/sdl-mac.log 2>&1 || { tail -40 build-deps/sdl-mac.log; exit 1; }
  ninja -C build-deps/sdl-mac install >> build-deps/sdl-mac.log 2>&1 || { tail -40 build-deps/sdl-mac.log; exit 1; }
fi
cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Release "${ARQ[@]}" \
  "-DCMAKE_PREFIX_PATH=$SDL_INST"
ninja -C build-macos
echo "macos ok"
