#!/bin/bash
# Big Nemu: compila la app en esta Mac.
# Uso: abre Terminal, escribe "bash " (con espacio), arrastra este archivo a la ventana y presiona Return.
cd "$(dirname "$0")"
REGISTRO="$PWD/registro-compilacion.txt"
exec > >(tee "$REGISTRO") 2>&1
set -e
echo "== Big Nemu: compilando para Mac (script v3.3) =="
# Lo descargado de internet llega con la marca de "cuarentena" de macOS, que impide
# ejecutar los scripts de esta carpeta. Se la quitamos solo a esta carpeta.
xattr -dr com.apple.quarantine "$PWD" 2>/dev/null || true

# 1. Herramientas de Apple (compilador, git)
if ! xcode-select -p >/dev/null 2>&1 || ! command -v clang >/dev/null 2>&1; then
  echo
  echo "Hace falta instalar las Herramientas de línea de comandos de Apple."
  echo "Se va a abrir una ventana: toca \"Instalar\" y espera a que termine (unos minutos)."
  echo "Cuando termine, vuelve a correr este archivo."
  xcode-select --install || true
  exit 0
fi

# 2. CMake y Ninja dentro de una carpeta propia (no toca nada más de tu Mac)
if [ ! -x .herramientas/bin/cmake ]; then
  echo "Instalando CMake y Ninja (solo la primera vez)..."
  python3 -m venv .herramientas
  .herramientas/bin/pip install --quiet --upgrade pip
  .herramientas/bin/pip install --quiet "cmake>=3.24,<4" ninja
fi
# Se usan directamente los programas de CMake y Ninja (sin los "lanzadores" de Python),
# porque macOS puede bloquear scripts descargados.
CMAKE_DIR="$(.herramientas/bin/python3 -c 'import cmake; print(cmake.CMAKE_BIN_DIR)')"
NINJA_DIR="$(.herramientas/bin/python3 -c 'import ninja; print(ninja.BIN_DIR)')"
export PATH="$CMAKE_DIR:$NINJA_DIR:$PATH"
echo "CMake: $(cmake --version | head -1) · Ninja: $(ninja --version)"

# 3. Compilar, probar y empaquetar
echo "Compilando (la primera vez tarda entre 5 y 15 minutos)..."
bash scripts/build-macos.sh
echo "Corriendo las pruebas..."
build-macos/pruebas
bash scripts/empaquetar-macos.sh

# 4. Dejar la app en Aplicaciones (y quitar las versiones viejas con otro nombre y logo;
#    tus juegos y partidas no se tocan: están en Application Support y se mudan solos)
APP="build-macos/Big Nemu.app"
for VIEJA in "GBUA Emulator" "Game Boy Ultra Advance" "Game Boy Ultra Advance Emulator"; do
  for D in /Applications "$HOME/Applications"; do
    [ -d "$D/$VIEJA.app" ] && rm -rf "$D/$VIEJA.app" && echo "Se quitó la app vieja: $D/$VIEJA.app"
  done
done
rm -rf "/Applications/Big Nemu.app" 2>/dev/null || true
if ditto "$APP" "/Applications/Big Nemu.app" 2>/dev/null; then
  DESTINO="/Applications"
else
  mkdir -p "$HOME/Applications"
  ditto "$APP" "$HOME/Applications/Big Nemu.app"
  DESTINO="$HOME/Applications"
fi
# macOS guarda los íconos viejos en memoria: se le avisa que la app cambió
touch "$DESTINO/Big Nemu.app"
LSREG=/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister
[ -x "$LSREG" ] && "$LSREG" -f "$DESTINO/Big Nemu.app" >/dev/null 2>&1 || true
killall Dock 2>/dev/null || true
echo
echo "== ¡Listo! =="
echo "La app quedó en: $DESTINO/Big Nemu.app"
echo "También hay un .zip para compartir en: $PWD/dist/"
open "$DESTINO"
