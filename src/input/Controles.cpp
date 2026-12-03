#include "input/Controles.h"

#include <SDL3/SDL.h>

#include "emu/Nucleo.h"

#include <algorithm>
#include <cstdlib>
#include <map>

namespace {
// En N64 el núcleo espera A en el bit B del RetroPad, B en Y y Z en L2.
uint32_t bitN64(const std::string& n) {
  if (n == "A") return Boton::B;
  if (n == "B") return Boton::Y;
  if (n == "Z") return Boton::L2;
  if (n == "L") return Boton::L;
  if (n == "R") return Boton::R;
  if (n == "Start") return Boton::Start;
  if (n == "Arriba") return Boton::Arriba;
  if (n == "Abajo") return Boton::Abajo;
  if (n == "Izquierda") return Boton::Izquierda;
  if (n == "Derecha") return Boton::Derecha;
  return 0;  // stick y botones C van por los ejes
}

bool presionado(SDL_Gamepad* g, int codigo) {
  if (codigo == kGatilloIzquierdo) return SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
  if (codigo == kGatilloDerecho) return SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
  return SDL_GetGamepadButton(g, (SDL_GamepadButton)codigo);
}

uint32_t bitDe(const std::string& n) {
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
  if (n == "X") return Boton::X;
  if (n == "Y") return Boton::Y;
  return 0;
}
constexpr int kUmbralStick = 16000;
}  // namespace

const char* grupoControles(Consola c) {
  switch (c) {
    case Consola::NES: return "nes";
    case Consola::SNES: return "snes";
    case Consola::N64: return "n64";
    default: return "gameboy";
  }
}

uint32_t botonesDesde(const Ajustes& a, Consola consola, const bool* teclado,
                      const std::vector<SDL_Gamepad*>& controles) {
  const std::string grupo = grupoControles(consola);
  const bool n64 = grupo == "n64";
  auto bit = [&](const std::string& n) { return n64 ? bitN64(n) : bitDe(n); };
  uint32_t b = 0;
  for (const auto& [nombre, sc] : teclasDe(a, grupo))
    if (teclado && sc > 0 && sc < SDL_SCANCODE_COUNT && teclado[sc]) b |= bit(nombre);
  for (SDL_Gamepad* g : controles) {
    if (!g) continue;
    for (const auto& [nombre, boton] : controlDe(a, grupo))
      if (presionado(g, boton)) b |= bit(nombre);
    if (n64) continue;  // en N64 el stick es analógico (ver ejesDesde)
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

std::array<int16_t, 4> ejesDesde(const Ajustes& a, Consola consola, const bool* teclado,
                                 const std::vector<SDL_Gamepad*>& controles) {
  std::array<int16_t, 4> ej{};
  if (consola != Consola::N64) return ej;
  // Cada nombre empuja un eje a fondo: {eje, dirección}
  static const std::map<std::string, std::pair<int, int>> kEjes = {
      {"Stick Izquierda", {0, -1}}, {"Stick Derecha", {0, 1}}, {"Stick Arriba", {1, -1}}, {"Stick Abajo", {1, 1}},
      {"C Izquierda", {2, -1}},     {"C Derecha", {2, 1}},     {"C Arriba", {3, -1}},     {"C Abajo", {3, 1}}};
  int suma[4] = {};
  auto empujar = [&](const std::string& n) {
    auto it = kEjes.find(n);
    if (it != kEjes.end()) suma[it->second.first] += it->second.second * 32767;
  };
  for (const auto& [nombre, sc] : teclasDe(a, "n64"))
    if (teclado && sc > 0 && sc < SDL_SCANCODE_COUNT && teclado[sc]) empujar(nombre);
  for (SDL_Gamepad* g : controles) {
    if (!g) continue;
    for (const auto& [nombre, boton] : controlDe(a, "n64"))
      if (presionado(g, boton)) empujar(nombre);
    const SDL_GamepadAxis ejesSdl[4] = {SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX,
                                        SDL_GAMEPAD_AXIS_RIGHTY};
    for (int k = 0; k < 4; ++k) {
      int v = SDL_GetGamepadAxis(g, ejesSdl[k]);
      if (std::abs(v) > std::abs(suma[k])) suma[k] = v;
    }
  }
  for (int k = 0; k < 4; ++k) ej[k] = (int16_t)std::clamp(suma[k], -32767, 32767);
  return ej;
}

const char* nombreTecla(int scancode) {
  const char* n = SDL_GetScancodeName((SDL_Scancode)scancode);
  return (n && *n) ? n : "?";
}

EstiloControl estiloControl(SDL_GamepadType tipo) {
  switch (tipo) {
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE: return EstiloControl::Xbox;
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5: return EstiloControl::PlayStation;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return EstiloControl::Nintendo;
    default: return EstiloControl::Generico;
  }
}

int maxJugadores(Consola c) {
  switch (c) {
    case Consola::NES:
    case Consola::SNES: return 2;
    case Consola::N64: return 4;
    default: return 1;
  }
}

std::vector<std::vector<SDL_Gamepad*>> repartirControles(Consola c, const std::vector<SDL_Gamepad*>& controles) {
  std::vector<std::vector<SDL_Gamepad*>> r(maxJugadores(c));
  for (size_t i = 0; i < controles.size(); ++i) r[i < r.size() ? i : 0].push_back(controles[i]);
  return r;
}

int jugadorDeControl(const std::vector<SDL_Gamepad*>& controles, SDL_Gamepad* g) {
  for (size_t i = 0; i < controles.size(); ++i)
    if (controles[i] == g) return (int)i + 1;
  return 0;
}
