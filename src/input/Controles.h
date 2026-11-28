#pragma once
#include <cstdint>
#include <vector>

#include "core/Rom.h"
#include "settings/Ajustes.h"

struct SDL_Gamepad;

// teclado: arreglo indexado por SDL_Scancode (como SDL_GetKeyboardState).
// Devuelve los botones RetroPad presionados (ver Boton en emu/Nucleo.h).
uint32_t botonesDesde(const Ajustes& a, Consola consola, const bool* teclado,
                      const std::vector<SDL_Gamepad*>& controles);
// Grupo de controles de una consola ("gameboy", "nes" o "snes").
const char* grupoControles(Consola c);
const char* nombreTecla(int scancode);
