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

TEST_CASE("controles: N64 tiene su grupo, con stick y botones C") {
  CHECK(std::string(grupoControles(Consola::N64)) == "n64");
  CHECK(botonesDeGrupo("n64").size() == 18);
  auto a = ajustesPredeterminados();
  bool teclado[SDL_SCANCODE_COUNT] = {};
  teclado[SDL_SCANCODE_X] = true;  // A del N64 = B del RetroPad (así lo espera el núcleo)
  teclado[SDL_SCANCODE_A] = true;  // Z = L2
  CHECK(botonesDesde(a, Consola::N64, teclado, {}) == (Boton::B | Boton::L2));
}

TEST_CASE("controles: en N64 las teclas mueven el stick y los botones C a fondo") {
  auto a = ajustesPredeterminados();
  bool teclado[SDL_SCANCODE_COUNT] = {};
  teclado[SDL_SCANCODE_LEFT] = true;  // stick a la izquierda
  teclado[SDL_SCANCODE_I] = true;     // C arriba
  auto ej = ejesDesde(a, Consola::N64, teclado, {});
  CHECK(ej[0] == -32767);
  CHECK(ej[1] == 0);
  CHECK(ej[2] == 0);
  CHECK(ej[3] == -32767);
  CHECK(botonesDesde(a, Consola::N64, teclado, {}) == 0);  // el stick no es la cruceta
  auto nada = ejesDesde(a, Consola::GBA, teclado, {});
  CHECK(nada[0] == 0);  // las demás consolas no usan sticks
}

TEST_CASE("controles: el gatillo izquierdo del control es Z en N64") {
  auto a = ajustesPredeterminados();
  CHECK(controlDe(a, "n64")["Z"] == kGatilloIzquierdo);
  CHECK(std::string(nombreGatillo(kGatilloIzquierdo)) == "LT");
  CHECK(std::string(nombreGatillo(kGatilloDerecho)) == "RT");
}

TEST_CASE("controles: cada tipo de control tiene su dibujo en el aviso") {
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_XBOX360) == EstiloControl::Xbox);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_XBOXONE) == EstiloControl::Xbox);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_PS4) == EstiloControl::PlayStation);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_PS5) == EstiloControl::PlayStation);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO) == EstiloControl::Nintendo);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_STANDARD) == EstiloControl::Generico);
  CHECK(estiloControl(SDL_GAMEPAD_TYPE_UNKNOWN) == EstiloControl::Generico);
}
