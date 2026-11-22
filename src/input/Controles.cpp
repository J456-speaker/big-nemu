#include "input/Controles.h"

#include <SDL3/SDL.h>

#include "emu/Emulador.h"

namespace {
uint16_t bitDe(const std::string& n) {
  if (n == "A") return Boton::A;
  if (n == "B") return Boton::B;
  if (n == "Select") return Boton::Select;
  if (n == "Start") return Boton::Start;
  if (n == "Derecha") return Boton::Derecha;
  if (n == "Izquierda") return Boton::Izquierda;
  if (n == "Arriba") return Boton::Arriba;
  if (n == "Abajo") return Boton::Abajo;
  if (n == "R") return Boton::R;
  if (n == "L") return Boton::L;
  return 0;
}
constexpr int kUmbralStick = 16000;
}  // namespace

uint16_t botonesDesde(const Ajustes& a, const bool* teclado, const std::vector<SDL_Gamepad*>& controles) {
  uint16_t b = 0;
  for (const auto& [nombre, sc] : a.teclas)
    if (teclado && sc > 0 && sc < SDL_SCANCODE_COUNT && teclado[sc]) b |= bitDe(nombre);
  for (SDL_Gamepad* g : controles) {
    if (!g) continue;
    for (const auto& [nombre, boton] : a.botonesControl)
      if (SDL_GetGamepadButton(g, (SDL_GamepadButton)boton)) b |= bitDe(nombre);
    int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX);
    int y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (x < -kUmbralStick) b |= Boton::Izquierda;
    if (x > kUmbralStick) b |= Boton::Derecha;
    if (y < -kUmbralStick) b |= Boton::Arriba;
    if (y > kUmbralStick) b |= Boton::Abajo;
  }
  // Izquierda y derecha a la vez confunden a algunos juegos.
  if ((b & Boton::Izquierda) && (b & Boton::Derecha)) b &= ~(Boton::Izquierda | Boton::Derecha);
  if ((b & Boton::Arriba) && (b & Boton::Abajo)) b &= ~(Boton::Arriba | Boton::Abajo);
  return b;
}

const char* nombreTecla(int scancode) {
  const char* n = SDL_GetScancodeName((SDL_Scancode)scancode);
  return (n && *n) ? n : "?";
}
