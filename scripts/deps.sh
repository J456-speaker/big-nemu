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
# Núcleos libretro (NES, SNES) y la cabecera libretro.h
[ -d libretro-fceumm ] || git clone -q --depth 1 https://github.com/libretro/libretro-fceumm
[ -d snes9x ] || git clone -q --depth 1 https://github.com/libretro/snes9x
[ -d mupen64plus-libretro-nx ] || git clone -q --depth 1 https://github.com/libretro/mupen64plus-libretro-nx
[ -d libretro-common ] || git clone -q --depth 1 https://github.com/libretro/libretro-common
cp -f libretro-common/include/libretro.h libretro.h
mkdir -p roms
if [ ! -f roms/FillRectangle.z64 ]; then
  TMPN="$(mktemp -d)"
  git clone -q --depth 1 --filter=blob:none --sparse https://github.com/PeterLemon/N64 "$TMPN/n64"
  git -C "$TMPN/n64" sparse-checkout set RDP/16BPP/Rectangle/FillRectangle/FillRectangle320x240
  cp "$TMPN/n64/RDP/16BPP/Rectangle/FillRectangle/FillRectangle320x240/FillRectangle16BPP320X240.N64" roms/FillRectangle.z64
  rm -rf "$TMPN"
fi
if [ ! -f roms/nestest.nes ] || [ ! -f roms/HelloWorld.sfc ]; then
  mkdir -p roms
  TMPR="$(mktemp -d)"
  git clone -q --depth 1 --filter=blob:none --sparse https://github.com/christopherpow/nes-test-roms "$TMPR/nes"
  git -C "$TMPR/nes" sparse-checkout set other
  git clone -q --depth 1 --filter=blob:none --sparse https://github.com/PeterLemon/SNES "$TMPR/snes"
  git -C "$TMPR/snes" sparse-checkout set HelloWorld
  cp "$TMPR/nes/other/nestest.nes" "$TMPR/snes/HelloWorld/HelloWorld.sfc" roms/
  rm -rf "$TMPR"
fi
if [ ! -f roms/cpu_instrs.gb ] || [ ! -f roms/hello.gba ] || [ ! -f roms/sram.gba ]; then
  mkdir -p roms
  TMPROMS="$(mktemp -d)"  # carpeta temporal nueva cada vez
  git clone -q --depth 1 https://github.com/jsmolka/gba-tests "$TMPROMS/gba-tests"
  git clone -q --depth 1 https://github.com/retrio/gb-test-roms "$TMPROMS/gb-test-roms"
  cp "$TMPROMS/gba-tests/ppu/hello.gba" "$TMPROMS/gba-tests/save/sram.gba" "$TMPROMS/gb-test-roms/cpu_instrs/cpu_instrs.gb" roms/
  rm -rf "$TMPROMS"
fi
# Juegos y audio de prueba propios (tono.gb emite un tono; tono.mp3 dura 2 s)
cp -f ../tests/fixtures/tono.gb ../tests/fixtures/tono.mp3 ../tests/fixtures/portada.png ../tests/fixtures/portada.jpg ../tests/fixtures/animado.gif roms/
echo "dependencias listas"
