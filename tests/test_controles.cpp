#include "doctest.h"
#include "util.h"
#include <SDL3/SDL.h>
#include <fstream>
#include "emu/Nucleo.h"
#include "input/Controles.h"
#include "settings/Ajustes.h"

TEST_CASE("controles: cada consola tiene su grupo y sus botones") {
  CHECK(std::string(grupoControles(Consola::GB)) == "gameboy");
  CHECK(std::string(grupoControles(Consola::GBA)) == "gameboy");
  CHECK(std::string(grupoControles(Consola::NES)) == "nes");
  CHECK(std::string(grupoControles(Consola::SNES)) == "snes");
  CHECK(botonesDeGrupo("gameboy").size() == 10);
  CHECK(botonesDeGrupo("nes").size() == 8);
  CHECK(botonesDeGrupo("snes").size() == 12);
}

TEST_CASE("controles: predeterminados de SNES con teclado y control") {
  auto a = ajustesPredeterminados();
  bool teclado[SDL_SCANCODE_COUNT] = {};
  teclado[SDL_SCANCODE_Z] = true;  // B
  teclado[SDL_SCANCODE_A] = true;  // Y
  teclado[SDL_SCANCODE_W] = true;  // R
  CHECK(botonesDesde(a, Consola::SNES, teclado, {}) == (Boton::B | Boton::Y | Boton::R));
  CHECK(teclasDe(a, "snes")["X"] == SDL_SCANCODE_S);
  CHECK(teclasDe(a, "snes")["L"] == SDL_SCANCODE_Q);
  // posición de Nintendo: abajo = B, derecha = A, izquierda = Y, arriba = X
  CHECK(controlDe(a, "snes")["B"] == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(controlDe(a, "snes")["A"] == SDL_GAMEPAD_BUTTON_EAST);
  CHECK(controlDe(a, "snes")["Y"] == SDL_GAMEPAD_BUTTON_WEST);
  CHECK(controlDe(a, "snes")["X"] == SDL_GAMEPAD_BUTTON_NORTH);
}

TEST_CASE("controles: en Game Boy la tecla A sigue siendo L, como antes") {
  auto a = ajustesPredeterminados();
  bool teclado[SDL_SCANCODE_COUNT] = {};
  teclado[SDL_SCANCODE_A] = true;
  CHECK(botonesDesde(a, Consola::GBA, teclado, {}) == Boton::L);
  CHECK(botonesDesde(a, Consola::NES, teclado, {}) == 0);  // la NES no tiene L
}

TEST_CASE("ajustes: los controles de la v2.8 quedan como los de Game Boy y los demás grupos se guardan") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "ajustes.json"); f << R"({"teclas":{"A":14},"control":{"A":1}})"; }
  auto a = cargarAjustes(t.ruta);
  CHECK(teclasDe(a, "gameboy")["A"] == 14);
  CHECK(controlDe(a, "gameboy")["A"] == 1);
  CHECK(teclasDe(a, "snes")["B"] == SDL_SCANCODE_Z);  // predeterminado
  teclasDe(a, "snes")["B"] = SDL_SCANCODE_K;
  controlDe(a, "nes")["Start"] = SDL_GAMEPAD_BUTTON_GUIDE;
  guardarAjustes(t.ruta, a);
  auto b = cargarAjustes(t.ruta);
  CHECK(teclasDe(b, "snes")["B"] == SDL_SCANCODE_K);
  CHECK(controlDe(b, "nes")["Start"] == SDL_GAMEPAD_BUTTON_GUIDE);
  CHECK(teclasDe(b, "gameboy")["A"] == 14);
}
