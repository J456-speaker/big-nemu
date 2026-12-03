#include "doctest.h"
#include "util.h"
#include "settings/Ajustes.h"
#include "input/Controles.h"
#include "emu/Nucleo.h"
#include <SDL3/SDL.h>

TEST_CASE("ajustes: predeterminados tienen los 10 botones") {
  auto a = ajustesPredeterminados();
  CHECK(a.teclas.size() == 10);
  CHECK(a.botonesControl.size() == 10);
  CHECK(a.teclas["A"] == SDL_SCANCODE_X);
  CHECK(a.teclas["Start"] == SDL_SCANCODE_RETURN);
  CHECK(a.botonesControl["A"] == SDL_GAMEPAD_BUTTON_SOUTH);
  CHECK(a.volumen == 80);
}

TEST_CASE("ajustes: ida y vuelta") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  a.volumen = 35;
  a.teclas["A"] = SDL_SCANCODE_K;
  a.pantallaCompleta = true;
  guardarAjustes(t.ruta, a);
  auto b = cargarAjustes(t.ruta);
  CHECK(b.volumen == 35);
  CHECK(b.teclas["A"] == SDL_SCANCODE_K);
  CHECK(b.teclas["B"] == SDL_SCANCODE_Z);
  CHECK(b.pantallaCompleta);
}

TEST_CASE("ajustes: archivo dañado da predeterminados") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "ajustes.json"); f << "no es json"; }
  auto b = cargarAjustes(t.ruta);
  CHECK(b.volumen == 80);
  CHECK(b.teclas.size() == 10);
}

TEST_CASE("controles: teclado falso") {
  auto a = ajustesPredeterminados();
  bool teclado[SDL_SCANCODE_COUNT] = {};
  teclado[SDL_SCANCODE_X] = true;
  teclado[SDL_SCANCODE_RIGHT] = true;
  CHECK(botonesDesde(a, Consola::GBA, teclado, {}) == (Boton::A | Boton::Derecha));
}

TEST_CASE("controles: nombre de tecla") {
  CHECK(std::string(nombreTecla(SDL_SCANCODE_X)) == "X");
}

TEST_CASE("ajustes: recuerda el fondo elegido") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  CHECK(a.fondo.empty());
  a.fondo = u8"Controles Arcoíris";
  guardarAjustes(t.ruta, a);
  CHECK(cargarAjustes(t.ruta).fondo == u8"Controles Arcoíris");
}

TEST_CASE("ajustes: música") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  CHECK(a.musicaActiva);
  CHECK(a.volumenMusica == 60);
  a.musicaActiva = false;
  a.volumenMusica = 25;
  a.cancion = u8"Canción ñ";
  guardarAjustes(t.ruta, a);
  auto b = cargarAjustes(t.ruta);
  CHECK_FALSE(b.musicaActiva);
  CHECK(b.volumenMusica == 25);
  CHECK(b.cancion == u8"Canción ñ");
}

TEST_CASE("ajustes: fondo en movimiento") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  CHECK(a.fondoEnMovimiento);
  a.fondoEnMovimiento = false;
  guardarAjustes(t.ruta, a);
  CHECK_FALSE(cargarAjustes(t.ruta).fondoEnMovimiento);
}

TEST_CASE("ajustes: recuerda los sonidos y los colores propios") {
  CarpetaTemporal t;
  Ajustes a = ajustesPredeterminados();
  CHECK(a.sonidos.empty());  // de fábrica: Clásico
  CHECK(a.colorMarcos == 0);
  CHECK(a.colorMenus == 0);
  a.sonidos = "Burbujas";
  a.colorMarcos = 0x33CC99FFu;
  a.colorMenus = 0x102040FFu;
  guardarAjustes(t.ruta, a);
  Ajustes b = cargarAjustes(t.ruta);
  CHECK(b.sonidos == "Burbujas");
  CHECK(b.colorMarcos == 0x33CC99FFu);
  CHECK(b.colorMenus == 0x102040FFu);
}
