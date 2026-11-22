# Uso: _mgba.sh <dir-build> [args cmake extra]
set -euo pipefail
B=$1; shift
OPTS="-DLIBMGBA_ONLY=ON -DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DUSE_LUA=OFF -DUSE_FFMPEG=OFF -DUSE_LIBZIP=OFF -DUSE_LZMA=OFF -DUSE_SQLITE3=OFF -DUSE_ELF=OFF -DUSE_DISCORD_RPC=OFF -DUSE_EDITLINE=OFF -DUSE_DEBUGGERS=OFF -DUSE_GDB_STUB=OFF -DUSE_EPOXY=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DCMAKE_BUILD_TYPE=Release"
if [ ! -f "$B/libmgba.a" ]; then
  cmake -S third_party/mgba -B "$B" -G Ninja $OPTS "$@" > "$B.log" 2>&1
  ninja -C "$B" >> "$B.log" 2>&1
fi
