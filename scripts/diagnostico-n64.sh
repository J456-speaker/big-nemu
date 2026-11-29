#!/bin/bash
# Prueba el N64 con distintas opciones y muestra si sale imagen (cambios > 1 = hay imagen).
cd "$(dirname "$0")/.."
probar() {
  local nombre="$1"; shift
  local salida linea estado
  salida=$(env "$@" BIGNEMU_LOG=1 ${PRUEBAS:-build-macos/pruebas} -tc="*N64 dibuja*" 2>&1)
  linea=$(echo "$salida" | grep -E "bignemu-gl: lectura" | tail -1 | sed 's/bignemu-gl: //')
  if echo "$salida" | grep -q "Status: SUCCESS"; then estado="IMAGEN OK"; else estado="sin imagen"; fi
  echo "$nombre: $estado | $linea"
}
probar "1 normal"            BIGNEMU_OPC=""
probar "2 ventana visible"   BIGNEMU_GL_VISIBLE=1 BIGNEMU_OPC=""
probar "3 sin hilo"          BIGNEMU_OPC="mupen64plus-ThreadedRenderer=False"
probar "4 sin guardar shad"  BIGNEMU_OPC="mupen64plus-EnableShadersStorage=False"
probar "5 sin copia color"   BIGNEMU_OPC="mupen64plus-EnableCopyColorToRDRAM=Off;mupen64plus-EnableCopyDepthToRDRAM=Off"
probar "6 sin FB emulado"    BIGNEMU_OPC="mupen64plus-EnableFBEmulation=False"
probar "7 todo junto"        BIGNEMU_OPC="mupen64plus-ThreadedRenderer=False;mupen64plus-EnableShadersStorage=False;mupen64plus-EnableCopyColorToRDRAM=Off;mupen64plus-EnableCopyDepthToRDRAM=Off"
probar "8 angrylion"         BIGNEMU_OPC="mupen64plus-rdp-plugin=angrylion;mupen64plus-rsp-plugin=cxd4"
