#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/Rom.h"
#include "settings/Ajustes.h"

#include <SDL3/SDL_gamepad.h>

// teclado: arreglo indexado por SDL_Scancode (como SDL_GetKeyboardState).
// Devuelve los botones RetroPad presionados (ver Boton en emu/Nucleo.h).
uint32_t botonesDesde(const Ajustes& a, Consola consola, const bool* teclado,
                      const std::vector<SDL_Gamepad*>& controles);
// Sticks analógicos (solo N64): {izquierdo X, izquierdo Y, derecho X, derecho Y}, -32767..32767.
std::array<int16_t, 4> ejesDesde(const Ajustes& a, Consola consola, const bool* teclado,
                                 const std::vector<SDL_Gamepad*>& controles);
// Forma del control para el aviso de "control conectado".
enum class EstiloControl { Xbox, PlayStation, Nintendo, Generico };
EstiloControl estiloControl(SDL_GamepadType tipo);

// Grupo de controles de una consola ("gameboy", "nes", "snes" o "n64").
const char* grupoControles(Consola c);
const char* nombreTecla(int scancode);
