#include "emu/Ritmo.h"

#include <algorithm>

double razonFrecuencia(double s) {
  // ±0,5 % como máximo: inaudible, pero corrige la deriva entre relojes.
  double desvio = (s - kColaObjetivo) / kColaObjetivo;  // -1 .. +inf
  return 1.0 + std::clamp(desvio * 0.005, -0.005, 0.005);
}

bool necesitaCuadroExtra(double s) { return s < kColaMinima; }
