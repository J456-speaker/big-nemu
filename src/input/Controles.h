#pragma once
#include <cstdint>
#include <vector>

#include "settings/Ajustes.h"

struct SDL_Gamepad;

// teclado: arreglo indexado por SDL_Scancode (como SDL_GetKeyboardState).
// Devuelve los botones RetroPad presionados (ver Boton en emu/Nucleo.h).
uint32_t botonesDesde(const Ajustes& a, const bool* teclado, const std::vector<SDL_Gamepad*>& controles);
const char* nombreTecla(int scancode);
