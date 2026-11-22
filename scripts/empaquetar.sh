#!/usr/bin/env bash
# Arma dist/Emulador-v1.2.zip a partir de build-windows/
set -euo pipefail
cd "$(dirname "$0")/.."
S=build-paquete/Emulador
rm -rf build-paquete && mkdir -p "$S/Tema"
cp build-windows/Emulador.exe build-windows/SDL3.dll "$S/"
x86_64-w64-mingw32-strip "$S/Emulador.exe"
cp dist/LEEME.txt dist/LICENCIAS.txt "$S/"
cp -r dist/Tema/. "$S/Tema/"
# Textos con saltos de línea de Windows para el Bloc de notas
for f in "$S"/*.txt "$S"/Tema/LEEME-ARTE.txt "$S"/Tema/tema.json; do sed -i 's/\r\{0,1\}$/\r/' "$f"; done
rm -f dist/Emulador-v1.2.zip
python3 scripts/zipear.py build-paquete Emulador dist/Emulador-v1.2.zip
python3 scripts/zipear.py build-paquete/Emulador Tema dist/Tema-NocheRetro.zip
ls -la dist/Emulador-v1.2.zip
