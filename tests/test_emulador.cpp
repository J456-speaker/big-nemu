#include "doctest.h"
#include "util.h"
#include "emu/Emulador.h"
#include <set>

static std::unique_ptr<Emulador> abrirPrueba(const char* rom, const fs::path& sav) {
  std::string err;
  auto r = cargarRom(romPrueba(rom), err);
  REQUIRE(r);
  auto e = Emulador::abrir(*r, sav, 48000, err);
  REQUIRE_MESSAGE(e, err);
  return e;
}

static size_t coloresDistintos(const Emulador& e) {
  std::set<uint32_t> c(e.imagen(), e.imagen() + e.ancho() * e.alto());
  return c.size();
}

TEST_CASE("emulador: GBA produce imagen 240x160") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 240);
  CHECK(e->alto() == 160);
  CHECK(coloresDistintos(*e) > 1);
  CHECK(e->cuadrosPorSegundo() == doctest::Approx(59.7275).epsilon(0.001));
}

TEST_CASE("emulador: GB produce imagen 160x144") {
  CarpetaTemporal t;
  auto e = abrirPrueba("cpu_instrs.gb", t.ruta / "c.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 160);
  CHECK(e->alto() == 144);
  CHECK(coloresDistintos(*e) > 1);
}

TEST_CASE("emulador: audio a 48000 Hz") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  std::vector<int16_t> buf(2 * 4096);
  size_t total = 0;
  for (int i = 0; i < 60; ++i) {
    e->ejecutarCuadro(0);
    size_t n;
    while ((n = e->leerAudio(buf.data(), 4096)) > 0) total += n;
  }
  CHECK(total > 40000);
  CHECK(total < 56000);
}

TEST_CASE("emulador: cargar estado vuelve al mismo punto") {
  CarpetaTemporal t;
  auto e = abrirPrueba("cpu_instrs.gb", t.ruta / "c.sav");
  for (int i = 0; i < 60; ++i) e->ejecutarCuadro(0);
  REQUIRE(e->guardarEstado(t.ruta / "e.ss1"));
  for (int i = 0; i < 30; ++i) e->ejecutarCuadro(0);
  std::vector<uint32_t> primera(e->imagen(), e->imagen() + e->ancho() * e->alto());
  for (int i = 0; i < 200; ++i) e->ejecutarCuadro(0);
  REQUIRE(e->cargarEstado(t.ruta / "e.ss1"));
  for (int i = 0; i < 30; ++i) e->ejecutarCuadro(0);
  std::vector<uint32_t> segunda(e->imagen(), e->imagen() + e->ancho() * e->alto());
  CHECK(primera == segunda);
}

TEST_CASE("emulador: cargar estado inexistente falla sin cerrar") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  CHECK_FALSE(e->cargarEstado(t.ruta / "no.ss1"));
  e->ejecutarCuadro(0);
}

TEST_CASE("emulador: la partida se escribe al cerrar, en ruta con acentos") {
  CarpetaTemporal t;
  fs::path sav = t.ruta / fs::u8path(u8"Partidas ñ") / "sram.sav";
  fs::create_directories(sav.parent_path());
  {
    auto e = abrirPrueba("sram.gba", sav);
    for (int i = 0; i < 300; ++i) e->ejecutarCuadro(0);
  }
  REQUIRE(fs::exists(sav));
  auto d = leerTodo(sav);
  CHECK(d.size() > 0);
  bool algoEscrito = false;
  for (auto b : d) if (b != 0xFF && b != 0) { algoEscrito = true; break; }
  CHECK(algoEscrito);
}

TEST_CASE("emulador: avisa si no puede crear la partida") {
  CarpetaTemporal t;
  std::string err;
  auto r = cargarRom(romPrueba("hello.gba"), err);
  REQUIRE(r);
  auto e = Emulador::abrir(*r, t.ruta / "no-existe" / "h.sav", 48000, err);
  CHECK_FALSE(e);
  CHECK(err == "No se pudo crear el archivo de partida en la carpeta Datos.");
}

TEST_CASE("emulador: un juego con sonido produce audio audible") {
  CarpetaTemporal t;
  auto e = abrirPrueba("tono.gb", t.ruta / "t.sav");
  std::vector<int16_t> buf(2 * 4096);
  int maximo = 0;
  for (int i = 0; i < 60; ++i) {
    e->ejecutarCuadro(0);
    size_t n;
    while ((n = e->leerAudio(buf.data(), 4096)) > 0)
      for (size_t k = 0; k < n * 2; ++k) maximo = std::max(maximo, std::abs((int)buf[k]));
  }
  CHECK(maximo > 2000);
}
