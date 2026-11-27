#pragma once
#include "imgui.h"

// Igual que ImGui::Button, pero el color cambia suave al pasar el cursor (o el foco del
// control), aparece un brillo alrededor y al tocarlo sale un pulso.
bool BotonAnimado(const char* etiqueta, const ImVec2& tam = ImVec2(0, 0));

// Animación del último elemento dibujado (para botones hechos a mano, como las tarjetas).
// Devuelve cuánto está "encima" (0..1) y dibuja el pulso si se acaba de tocar.
float animarUltimo(bool tocado, float redondeo);
