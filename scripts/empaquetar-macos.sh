#!/usr/bin/env bash
# Firma la app de forma local (sin cuenta de desarrollador) y arma el .zip para Mac.
set -euo pipefail
cd "$(dirname "$0")/.."
APP="build-macos/Game Boy Ultra Advance.app"
codesign --force --deep --sign - "$APP"
lipo -info "$APP/Contents/MacOS/Game Boy Ultra Advance"
S="build-paquete-mac/Game Boy Ultra Advance Emulator"
rm -rf build-paquete-mac && mkdir -p "$S"
ditto "$APP" "$S/Game Boy Ultra Advance.app"
cp dist/LEEME-MAC.txt "$S/LEEME.txt"
cp dist/LICENCIAS.txt "$S/"
mkdir -p dist
rm -f dist/GameBoyUltraAdvance-Mac-v2.3.zip
(cd build-paquete-mac && ditto -c -k --sequesterRsrc --keepParent "Game Boy Ultra Advance Emulator" ../dist/GameBoyUltraAdvance-Mac-v2.3.zip)
ls -la dist/GameBoyUltraAdvance-Mac-v2.3.zip
