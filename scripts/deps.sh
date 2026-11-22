#!/usr/bin/env bash
# Descarga las dependencias en third_party/ (idempotente)
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p third_party && cd third_party
SDLV=3.4.20
[ -d mgba ] || git clone -q --depth 1 -b 0.10.5 https://github.com/mgba-emu/mgba
[ -d imgui ] || git clone -q --depth 1 -b v1.92.9 https://github.com/ocornut/imgui
[ -d dr_libs ] || git clone -q --depth 1 -b mp3-0.7.4 https://github.com/mackron/dr_libs
[ -d stb ] || git clone -q --depth 1 https://github.com/nothings/stb
if [ ! -d miniz ]; then curl -sSLf -o /tmp/miniz.zip https://github.com/richgel999/miniz/releases/download/3.0.2/miniz-3.0.2.zip && mkdir miniz && unzip -q /tmp/miniz.zip miniz.c miniz.h -d miniz; fi
[ -f json.hpp ] || curl -sSLf -o json.hpp https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
[ -f doctest.h ] || curl -sSLf -o doctest.h https://github.com/doctest/doctest/releases/download/v2.4.11/doctest.h
if [ ! -d SDL3-src ]; then curl -sSLf https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/SDL3-$SDLV.tar.gz | tar xz && mv SDL3-$SDLV SDL3-src; fi
if [ ! -d SDL3-mingw ]; then curl -sSLf https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/SDL3-devel-$SDLV-mingw.tar.gz | tar xz && mv SDL3-$SDLV/x86_64-w64-mingw32 SDL3-mingw && rm -rf SDL3-$SDLV; fi
if [ ! -d roms ]; then
  mkdir roms
  git clone -q --depth 1 https://github.com/jsmolka/gba-tests /tmp/gba-tests
  git clone -q --depth 1 https://github.com/retrio/gb-test-roms /tmp/gb-test-roms
  cp /tmp/gba-tests/ppu/hello.gba /tmp/gba-tests/save/sram.gba /tmp/gb-test-roms/cpu_instrs/cpu_instrs.gb roms/
fi
if [ ! -f roms/tono.mp3 ]; then
  ffmpeg -loglevel error -f lavfi -i "sine=frequency=440:duration=2" -ac 2 -ar 44100 -b:a 128k roms/tono.mp3
fi
echo "dependencias listas"
