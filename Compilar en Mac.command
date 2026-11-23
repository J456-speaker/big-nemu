#!/bin/bash
# Game Boy Ultra Advance Emulator: compila la app en esta Mac.
# Uso: abre Terminal, escribe "bash " (con espacio), arrastra este archivo a la ventana y presiona Return.
cd "$(dirname "$0")"
REGISTRO="$PWD/registro-compilacion.txt"
exec > >(tee "$REGISTRO") 2>&1
set -e
echo "== Game Boy Ultra Advance Emulator: compilando para Mac (script v2.4d) =="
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

# 4. Dejar la app en Aplicaciones
APP="build-macos/Game Boy Ultra Advance.app"
rm -rf "/Applications/Game Boy Ultra Advance.app" 2>/dev/null || true
if ditto "$APP" "/Applications/Game Boy Ultra Advance.app" 2>/dev/null; then
  DESTINO="/Applications"
else
  mkdir -p "$HOME/Applications"
  ditto "$APP" "$HOME/Applications/Game Boy Ultra Advance.app"
  DESTINO="$HOME/Applications"
fi
echo
echo "== ¡Listo! =="
echo "La app quedó en: $DESTINO/Game Boy Ultra Advance.app"
echo "También hay un .zip para compartir en: $PWD/dist/"
open "$DESTINO"
