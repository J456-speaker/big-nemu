#!/usr/bin/env bash
# Compila los núcleos libretro de Big Nemu desde sus fuentes (third_party/, ver deps.sh).
# Uso: nucleos.sh linux|windows|macos <carpeta-salida>
# Deja en la salida: mgba_libretro, fceumm_libretro y snes9x_libretro (.so / .dll / .dylib).
set -euo pipefail
cd "$(dirname "$0")/.."
PLAT=$1
SALIDA=$2
RAIZ=$PWD
mkdir -p "$SALIDA" build-deps
case "$PLAT" in
  linux) EXT=so; MK=unix ;;
  windows) EXT=dll; MK=win ;;
  macos) EXT=dylib; MK=osx ;;
  *) echo "plataforma desconocida: $PLAT"; exit 1 ;;
esac
NUCLEOS_JOBS=${NUCLEOS_JOBS:-$( (nproc || sysctl -n hw.ncpu) 2>/dev/null || echo 4)}

# Cada núcleo se compila en una copia propia por plataforma, para no mezclar objetos.
copia() {  # copia <fuente> <destino>
  if [ ! -d "$2" ]; then mkdir -p "$2" && cp -R "$1/." "$2/"; fi
}

hacer() {  # hacer <carpeta> <makefile> [variables...]
  local dir=$1 mf=$2; shift 2
  if [ "$PLAT" = windows ]; then
    make -C "$dir" -f "$mf" -j"$NUCLEOS_JOBS" platform=$MK CC=x86_64-w64-mingw32-gcc-posix \
      CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar \
      LDFLAGS="-static-libgcc -static-libstdc++ -static" "$@"
  else
    make -C "$dir" -f "$mf" -j"$NUCLEOS_JOBS" platform=$MK "$@"
  fi
}

# --- FCEUmm (NES) ---
if [ ! -f "$SALIDA/fceumm_libretro.$EXT" ]; then
  copia third_party/libretro-fceumm "build-deps/fceumm-$PLAT"
  hacer "build-deps/fceumm-$PLAT" Makefile.libretro > "build-deps/fceumm-$PLAT.log" 2>&1 || { tail -20 "build-deps/fceumm-$PLAT.log"; exit 1; }
  cp "build-deps/fceumm-$PLAT/fceumm_libretro.$EXT" "$SALIDA/"
fi

# --- Snes9x (SNES) ---
if [ ! -f "$SALIDA/snes9x_libretro.$EXT" ]; then
  copia third_party/snes9x "build-deps/snes9x-$PLAT"
  hacer "build-deps/snes9x-$PLAT/libretro" Makefile > "build-deps/snes9x-$PLAT.log" 2>&1 || { tail -20 "build-deps/snes9x-$PLAT.log"; exit 1; }
  cp "build-deps/snes9x-$PLAT/libretro/snes9x_libretro.$EXT" "$SALIDA/"
fi

# --- Mupen64Plus-Next (N64; dibuja con OpenGL). Es grande: pocos trabajos a la vez para no
#     quedarse sin memoria. En Windows, LDFLAGS por entorno para que el Makefile le sume lo suyo.
if [ ! -f "$SALIDA/mupen64plus_next_libretro.$EXT" ]; then
  copia third_party/mupen64plus-libretro-nx "build-deps/n64-$PLAT"
  # Las herramientas nuevas de Apple siempre definen TARGET_OS_MAC, y el libpng y el zlib que
  # trae Mupen lo confunden con las Mac antiguas (buscan <fp.h>, rompen fdopen). Se quita esa condición.
  grep -rl --include='*.h' --include='*.c' "|| defined(TARGET_OS_MAC)" "build-deps/n64-$PLAT" \
    | while IFS= read -r f; do perl -pi -e 's/ \|\| defined\(TARGET_OS_MAC\)//' "$f"; done
  J=$(( NUCLEOS_JOBS > 4 ? 4 : NUCLEOS_JOBS ))
  if [ "$PLAT" = windows ]; then
    LDFLAGS="-static" make -C "build-deps/n64-$PLAT" -j"$J" platform=win MSYSTEM=MINGW64 \
      CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar \
      > "build-deps/n64-$PLAT.log" 2>&1 || { tail -20 "build-deps/n64-$PLAT.log"; exit 1; }
  else
    make -C "build-deps/n64-$PLAT" -j"$J" platform=$MK > "build-deps/n64-$PLAT.log" 2>&1 \
      || { tail -20 "build-deps/n64-$PLAT.log"; exit 1; }
  fi
  cp "build-deps/n64-$PLAT/mupen64plus_next_libretro.$EXT" "$SALIDA/"
fi

# --- mGBA (GB, GBC, GBA), la misma versión 0.10.5 de siempre ---
if [ ! -f "$SALIDA/mgba_libretro.$EXT" ]; then
  B="build-deps/mgba-retro-$PLAT"
  OPTS=(-DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DBUILD_LIBRETRO=ON -DLIBMGBA_ONLY=OFF -DBUILD_QT=OFF -DBUILD_SDL=OFF
        -DBUILD_STATIC=OFF -DBUILD_SHARED=OFF -DUSE_LUA=OFF -DUSE_FFMPEG=OFF -DUSE_LIBZIP=OFF -DUSE_MINIZIP=OFF
        -DUSE_LZMA=OFF -DUSE_SQLITE3=OFF -DUSE_ELF=OFF -DUSE_DISCORD_RPC=OFF -DUSE_EDITLINE=OFF -DUSE_DEBUGGERS=OFF
        -DUSE_GDB_STUB=OFF -DUSE_EPOXY=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DUSE_PNG=OFF
        -DUSE_ZLIB=OFF -DBUILD_SUITE=OFF -DBUILD_CINEMA=OFF -DCMAKE_BUILD_TYPE=Release)
  if [ "$PLAT" = windows ]; then
    # SKIP_LIBRARY: solo el núcleo libretro (sin él, mGBA exige libepoxy en Windows)
    OPTS+=(-DSKIP_LIBRARY=ON -DCMAKE_TOOLCHAIN_FILE="$RAIZ/cmake/mingw.cmake"
           "-DCMAKE_SHARED_LINKER_FLAGS=-static-libgcc -static-libstdc++ -static")
  fi
  if [ "$PLAT" = macos ] && [ -n "${CMAKE_OSX_ARCHITECTURES:-}" ]; then
    OPTS+=(-DCMAKE_OSX_ARCHITECTURES="$CMAKE_OSX_ARCHITECTURES")
  fi
  "${CMAKE:-cmake}" -S third_party/mgba -B "$B" -G Ninja "${OPTS[@]}" > "$B.log" 2>&1 || { tail -20 "$B.log"; exit 1; }
  "${NINJA:-ninja}" -C "$B" >> "$B.log" 2>&1 || { tail -20 "$B.log"; exit 1; }
  cp "$B/mgba_libretro.$EXT" "$SALIDA/"
fi
echo "núcleos listos en $SALIDA"
