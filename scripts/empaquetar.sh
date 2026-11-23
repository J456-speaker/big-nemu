#!/usr/bin/env bash
# Arma dist/Emulador-v2.0.zip a partir de build-windows/
set -euo pipefail
cd "$(dirname "$0")/.."
S="build-paquete/Game Boy Ultra Advance Emulator"
rm -rf build-paquete && mkdir -p "$S/Tema"
cp build-windows/GameBoyUltraAdvance.exe "$S/"
x86_64-w64-mingw32-strip "$S/GameBoyUltraAdvance.exe"
cp dist/LEEME.txt dist/LICENCIAS.txt "$S/"
cp -r dist/Tema/. "$S/Tema/"
mkdir -p "$S/Incluidos" && cp -r dist/Incluidos/. "$S/Incluidos/"
# Textos con saltos de línea de Windows para el Bloc de notas
for f in "$S"/*.txt "$S"/Tema/LEEME-ARTE.txt "$S"/Tema/tema.json; do sed -i 's/\r\{0,1\}$/\r/' "$f"; done
rm -f dist/GameBoyUltraAdvance-v2.4.zip
python3 scripts/zipear.py build-paquete "Game Boy Ultra Advance Emulator" dist/GameBoyUltraAdvance-v2.4.zip
python3 scripts/zipear.py "$S" Tema dist/Tema-NocheRetro.zip
ls -la dist/GameBoyUltraAdvance-v2.4.zip
