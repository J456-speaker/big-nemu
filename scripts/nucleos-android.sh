#!/usr/bin/env bash
# Compila los núcleos de Big Nemu para Android (arm64-v8a) con el NDK. Lo usa GitHub Actions.
# Uso: ANDROID_NDK=/ruta/al/ndk bash scripts/nucleos-android.sh <carpeta-salida>
# Deja: libmgba_libretro.so, libfceumm_libretro.so y libsnes9x_libretro.so
set -euo pipefail
cd "$(dirname "$0")/.."
SALIDA=$(mkdir -p "$1" && cd "$1" && pwd)
NDK=${ANDROID_NDK:?falta ANDROID_NDK}
J=$(nproc)
NDKB=(APP_ABI=arm64-v8a APP_PLATFORM=android-26 NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=jni/Android.mk
      NDK_APPLICATION_MK=jni/Application.mk "-j$J")

# FCEUmm (NES) y Snes9x (SNES): ndk-build con su propio jni/Android.mk
(cd third_party/libretro-fceumm && "$NDK/ndk-build" "${NDKB[@]}" > /dev/null)
cp third_party/libretro-fceumm/libs/arm64-v8a/libretro.so "$SALIDA/libfceumm_libretro.so"
(cd third_party/snes9x/libretro && "$NDK/ndk-build" "${NDKB[@]}" > /dev/null)
cp third_party/snes9x/libretro/libs/arm64-v8a/libretro.so "$SALIDA/libsnes9x_libretro.so"

# mGBA (GB, GBC, GBA): CMake con el NDK, solo el núcleo libretro
B=build-deps/mgba-android
cmake -S third_party/mgba -B "$B" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DBUILD_LIBRETRO=ON -DSKIP_LIBRARY=ON -DLIBMGBA_ONLY=OFF -DBUILD_QT=OFF \
  -DBUILD_SDL=OFF -DBUILD_STATIC=OFF -DBUILD_SHARED=OFF -DUSE_LUA=OFF -DUSE_FFMPEG=OFF -DUSE_LIBZIP=OFF \
  -DUSE_MINIZIP=OFF -DUSE_LZMA=OFF -DUSE_SQLITE3=OFF -DUSE_ELF=OFF -DUSE_DISCORD_RPC=OFF -DUSE_EDITLINE=OFF \
  -DUSE_DEBUGGERS=OFF -DUSE_GDB_STUB=OFF -DUSE_EPOXY=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF \
  -DUSE_PNG=OFF -DUSE_ZLIB=OFF -DBUILD_SUITE=OFF -DBUILD_CINEMA=OFF -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$B" -j"$J" > /dev/null
cp "$B/mgba_libretro.so" "$SALIDA/libmgba_libretro.so"

# Cada núcleo debe exportar las funciones de libretro
NM=$(ls "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-nm | head -1)
for f in "$SALIDA"/*.so; do
  "$NM" -D "$f" | grep -q " T retro_run" || { echo "falta retro_run en $f"; exit 1; }
  echo "ok $(basename "$f") $(du -h "$f" | cut -f1)"
done
