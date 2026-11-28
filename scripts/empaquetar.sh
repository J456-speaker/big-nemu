#!/usr/bin/env bash
# Arma dist/Emulador-v2.0.zip a partir de build-windows/
set -euo pipefail
cd "$(dirname "$0")/.."
S="build-paquete/Big Nemu"
rm -rf build-paquete && mkdir -p "$S/Tema"
cp build-windows/BigNemu.exe "$S/"
x86_64-w64-mingw32-strip "$S/BigNemu.exe"
cp dist/LEEME.txt dist/LICENCIAS.txt "$S/"
cp -r dist/Tema/. "$S/Tema/"
mkdir -p "$S/Incluidos" && cp -r dist/Incluidos/. "$S/Incluidos/"
mkdir -p "$S/Nucleos" "$S/Licencias" && cp build-windows/Nucleos/*.dll "$S/Nucleos/" && cp dist/Licencias/*.txt "$S/Licencias/"
x86_64-w64-mingw32-strip "$S"/Nucleos/*.dll
# Textos con saltos de línea de Windows para el Bloc de notas
for f in "$S"/*.txt "$S"/Licencias/*.txt "$S"/Tema/LEEME-ARTE.txt "$S"/Tema/tema.json; do sed -i 's/\r\{0,1\}$/\r/' "$f"; done
rm -f dist/BigNemu-v2.8.zip
python3 scripts/zipear.py build-paquete "Big Nemu" dist/BigNemu-v2.8.zip
python3 scripts/zipear.py "$S" Tema dist/Tema-NocheRetro.zip
ls -la dist/BigNemu-v2.8.zip
