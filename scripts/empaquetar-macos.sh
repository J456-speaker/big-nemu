#!/usr/bin/env bash
# Firma la app de forma local (sin cuenta de desarrollador) y arma el .zip para Mac.
set -euo pipefail
cd "$(dirname "$0")/.."
APP="build-macos/Big Nemu.app"
# Primero los núcleos (están en Resources, donde --deep no llega) y después la app
codesign --force --sign - "$APP/Contents/Resources/Nucleos/"*.dylib
codesign --force --deep --sign - "$APP"
lipo -info "$APP/Contents/MacOS/Big Nemu"
S="build-paquete-mac/Big Nemu"
rm -rf build-paquete-mac && mkdir -p "$S"
ditto "$APP" "$S/Big Nemu.app"
cp dist/LEEME-MAC.txt "$S/LEEME.txt"
cp dist/LICENCIAS.txt "$S/"
mkdir -p "$S/Licencias" && cp dist/Licencias/*.txt "$S/Licencias/"
mkdir -p dist
rm -f dist/BigNemu-Mac-v3.3.zip
(cd build-paquete-mac && ditto -c -k --sequesterRsrc --keepParent "Big Nemu" ../dist/BigNemu-Mac-v3.3.zip)
ls -la dist/BigNemu-Mac-v3.3.zip
