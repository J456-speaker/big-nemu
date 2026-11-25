#!/usr/bin/env bash
# Firma la app de forma local (sin cuenta de desarrollador) y arma el .zip para Mac.
set -euo pipefail
cd "$(dirname "$0")/.."
APP="build-macos/GBUA Emulator.app"
codesign --force --deep --sign - "$APP"
lipo -info "$APP/Contents/MacOS/GBUA Emulator"
S="build-paquete-mac/GBUA Emulator"
rm -rf build-paquete-mac && mkdir -p "$S"
ditto "$APP" "$S/GBUA Emulator.app"
cp dist/LEEME-MAC.txt "$S/LEEME.txt"
cp dist/LICENCIAS.txt "$S/"
mkdir -p dist
rm -f dist/GBUAEmulator-Mac-v2.5.zip
(cd build-paquete-mac && ditto -c -k --sequesterRsrc --keepParent "GBUA Emulator" ../dist/GBUAEmulator-Mac-v2.5.zip)
ls -la dist/GBUAEmulator-Mac-v2.5.zip
