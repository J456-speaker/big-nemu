#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/Rom.h"

// Un botón táctil redondo (la cruceta es uno grande que da direcciones según dónde se toque).
struct BotonTactil {
  std::string nombre;  // "A", "B", "X", "Y", "L", "R", "Start", "Select" o "Cruceta"
  float cx, cy, radio;
  uint32_t bits;  // bits RetroPad (la cruceta: 0, se calcula por ángulo)
};

// Dónde va cada botón según la consola y el tamaño de pantalla (en píxeles).
std::vector<BotonTactil> distribucionTactil(Consola c, float ancho, float alto, float dpi);

// Botones RetroPad que aprietan los dedos (posiciones en píxeles).
uint32_t botonesTactiles(const std::vector<BotonTactil>& botones, const std::vector<std::pair<float, float>>& dedos);
