#include "doctest.h"
#include "util.h"
#include "emu/Nucleo.h"
#include "emu/Nucleos.h"
#include <set>
#include <SDL3/SDL.h>

static std::unique_ptr<Nucleo> abrirPrueba(const char* rom, const fs::path& sav) {
  std::string err;
  auto r = cargarRom(romPrueba(rom), err);
  REQUIRE_MESSAGE(r, err);
  auto e = Nucleo::abrir(rutaNucleo(PRUEBAS_NUCLEOS, r->consola), *r, sav, err);
  REQUIRE_MESSAGE(e, err);
  return e;
}

static size_t coloresDistintos(const Nucleo& e) {
  std::set<uint32_t> c(e.imagen(), e.imagen() + e.ancho() * e.alto());
  return c.size();
}

TEST_CASE("nucleo: GBA produce imagen 240x160") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 240);
  CHECK(e->alto() == 160);
  CHECK(coloresDistintos(*e) > 1);
  CHECK(e->cuadrosPorSegundo() == doctest::Approx(59.7275).epsilon(0.001));
  CHECK(e->info().nombre == "mGBA");
}

TEST_CASE("nucleo: GB produce imagen 160x144") {
  CarpetaTemporal t;
  auto e = abrirPrueba("cpu_instrs.gb", t.ruta / "c.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 160);
  CHECK(e->alto() == 144);
  CHECK(coloresDistintos(*e) > 1);
}

TEST_CASE("nucleo: NES produce imagen 256 de ancho") {
  CarpetaTemporal t;
  auto e = abrirPrueba("nestest.nes", t.ruta / "n.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 256);
  CHECK(e->alto() >= 224);
  CHECK(coloresDistintos(*e) > 1);
  CHECK(e->cuadrosPorSegundo() == doctest::Approx(60.1).epsilon(0.01));
}

TEST_CASE("nucleo: SNES produce imagen 256 de ancho") {
  CarpetaTemporal t;
  auto e = abrirPrueba("HelloWorld.sfc", t.ruta / "s.sav");
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() == 256);
  CHECK(e->alto() >= 224);
  CHECK(coloresDistintos(*e) > 1);
}

TEST_CASE("nucleo: el audio llega a la frecuencia del núcleo") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  REQUIRE(e->frecuenciaAudio() > 20000);
  std::vector<int16_t> buf(2 * 4096);
  size_t total = 0;
  for (int i = 0; i < 60; ++i) {
    e->ejecutarCuadro(0);
    size_t n;
    while ((n = e->leerAudio(buf.data(), 4096)) > 0) total += n;
  }
  // un segundo de juego da alrededor de un segundo de audio
  CHECK(total > e->frecuenciaAudio() * 0.85);
  CHECK(total < e->frecuenciaAudio() * 1.15);
}

TEST_CASE("nucleo: un juego con sonido produce audio audible") {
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

TEST_CASE("nucleo: cargar estado vuelve al mismo punto") {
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

TEST_CASE("nucleo: cargar estado inexistente o dañado falla sin cerrar") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  CHECK_FALSE(e->cargarEstado(t.ruta / "no.ss1"));
  escribirTodo(t.ruta / "malo.ss1", {1, 2, 3});
  CHECK_FALSE(e->cargarEstado(t.ruta / "malo.ss1"));
  e->ejecutarCuadro(0);
}

TEST_CASE("nucleo: la partida se escribe al cerrar, en ruta con acentos") {
  CarpetaTemporal t;
  fs::path sav = t.ruta / fs::u8path(u8"Partidas ñ") / "sram.sav";
  fs::create_directories(sav.parent_path());
  {
    auto e = abrirPrueba("sram.gba", sav);
    for (int i = 0; i < 300; ++i) e->ejecutarCuadro(0);
  }
  REQUIRE(fs::exists(sav));
  auto d = leerTodo(sav);
  bool algoEscrito = false;
  for (auto b : d) if (b != 0xFF && b != 0) { algoEscrito = true; break; }
  CHECK(algoEscrito);
}

TEST_CASE("nucleo: una partida de la v2.8 (SRAM cruda) se carga en la memoria del juego") {
  CarpetaTemporal t;
  fs::path sav = t.ruta / "sram.sav";
  std::vector<uint8_t> patron(32768);
  for (size_t i = 0; i < patron.size(); ++i) patron[i] = (uint8_t)(i * 7 + 3);
  escribirTodo(sav, patron);
  { auto e = abrirPrueba("sram.gba", sav); }  // abrir y cerrar sin jugar
  auto d = leerTodo(sav);
  REQUIRE(d.size() >= patron.size());
  CHECK(std::equal(patron.begin(), patron.end(), d.begin()));
}

TEST_CASE("nucleo: avisa si no puede crear la partida") {
  CarpetaTemporal t;
  std::string err;
  auto r = cargarRom(romPrueba("hello.gba"), err);
  REQUIRE(r);
  auto e = Nucleo::abrir(rutaNucleo(PRUEBAS_NUCLEOS, r->consola), *r, t.ruta / "no-existe" / "h.sav", err);
  CHECK_FALSE(e);
  CHECK(err == "No se pudo crear el archivo de partida en la carpeta Datos.");
}

TEST_CASE("nucleo: librería inexistente da un error legible") {
  CarpetaTemporal t;
  std::string err;
  auto r = cargarRom(romPrueba("nestest.nes"), err);
  REQUIRE(r);
  auto e = Nucleo::abrir(rutaNucleo(t.ruta, Consola::NES), *r, t.ruta / "n.sav", err);
  CHECK_FALSE(e);
  CHECK(err.find("fceumm_libretro") != std::string::npos);
}

TEST_CASE("nucleo: se puede leer la información sin abrir un juego") {
  auto i = leerInfoNucleo(rutaNucleo(PRUEBAS_NUCLEOS, Consola::SNES));
  REQUIRE(i);
  CHECK(i->nombre == "Snes9x");
  CHECK_FALSE(i->version.empty());
  CHECK_FALSE(leerInfoNucleo("/no/existe.so"));
}

TEST_CASE("nucleo: archivos de núcleo por consola") {
  CHECK(std::string(archivoNucleo(Consola::GB)) == "mgba_libretro");
  CHECK(std::string(archivoNucleo(Consola::GBC)) == "mgba_libretro");
  CHECK(std::string(archivoNucleo(Consola::GBA)) == "mgba_libretro");
  CHECK(std::string(archivoNucleo(Consola::NES)) == "fceumm_libretro");
  CHECK(std::string(archivoNucleo(Consola::SNES)) == "snes9x_libretro");
}

TEST_CASE("nucleo: SNES .smc con 512 bytes de copiadora arranca igual") {
  CarpetaTemporal t;
  auto d = leerTodo(romPrueba("HelloWorld.sfc"));
  d.insert(d.begin(), 512, 0);
  escribirTodo(t.ruta / "hola.smc", d);
  std::string err;
  auto r = cargarRom(t.ruta / "hola.smc", err);
  REQUIRE_MESSAGE(r, err);
  auto e = Nucleo::abrir(rutaNucleo(PRUEBAS_NUCLEOS, r->consola), *r, t.ruta / "s.sav", err);
  REQUIRE_MESSAGE(e, err);
  for (int i = 0; i < 120; ++i) e->ejecutarCuadro(0);
  CHECK(coloresDistintos(*e) > 1);
}

TEST_CASE("nucleo: N64 dibuja con OpenGL y la imagen llega a Big Nemu") {
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
    MESSAGE("sin pantalla: se salta la prueba de N64");
    return;
  }
  CarpetaTemporal t;
  auto e = abrirPrueba("FillRectangle.z64", t.ruta / "n64.sav");
  for (int i = 0; i < 180; ++i) e->ejecutarCuadro(0);
  CHECK(e->ancho() >= 320);
  CHECK(e->alto() >= 240);
  CHECK(coloresDistintos(*e) > 1);
  CHECK(e->cuadrosPorSegundo() == doctest::Approx(60).epsilon(0.02));
  CHECK(e->info().nombre == "Mupen64Plus-Next");
  CHECK(e->guardarEstado(t.ruta / "n64.ss1"));  // los estados también funcionan en N64
  for (int i = 0; i < 30; ++i) e->ejecutarCuadro(0);
  CHECK(e->cargarEstado(t.ruta / "n64.ss1"));
  e->ejecutarCuadro(0);
  e.reset();
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

TEST_CASE("nucleo: los ejes del stick llegan al núcleo") {
  CarpetaTemporal t;
  auto e = abrirPrueba("hello.gba", t.ruta / "h.sav");
  e->fijarEjes(12000, -32767, 0, 5);
  CHECK(e->eje(0, 0) == 12000);
  CHECK(e->eje(0, 1) == -32767);
  CHECK(e->eje(1, 1) == 5);
}

TEST_CASE("nucleo: en Android el núcleo se busca por nombre de librería del APK") {
  CHECK(std::string(nombreLibreriaAndroid(Consola::GBA)) == "libmgba_libretro.so");
  CHECK(std::string(nombreLibreriaAndroid(Consola::GB)) == "libmgba_libretro.so");
  CHECK(std::string(nombreLibreriaAndroid(Consola::NES)) == "libfceumm_libretro.so");
  CHECK(std::string(nombreLibreriaAndroid(Consola::SNES)) == "libsnes9x_libretro.so");
}

TEST_CASE("nucleo: multijugador, el jugador 2 tiene sus propios botones y ejes") {
  CarpetaTemporal t;
  auto e = abrirPrueba("nestest.nes", t.ruta / "n.sav");
  e->fijarBotonesJugador(1, 0x5);
  e->fijarEjes(2, 100, -200, 0, 0);
  for (int i = 0; i < 10; ++i) e->ejecutarCuadro(0x1);
  CHECK(e->botonesJugador(0) == 0x1);
  CHECK(e->botonesJugador(1) == 0x5);
  CHECK(e->eje(0, 0, 2) == 100);
  CHECK(e->eje(0, 1, 2) == -200);
  CHECK(e->eje(0, 0) == 0);  // el jugador 1 no se mezcla
  CHECK(e->consultasJugador(1) > 0);  // el núcleo de NES pregunta por el control 2
}

TEST_CASE("nucleo: multijugador, el núcleo de SNES pregunta por el control 2") {
  CarpetaTemporal t;
  auto e = abrirPrueba("HelloWorld.sfc", t.ruta / "s.srm");
  for (int i = 0; i < 10; ++i) e->ejecutarCuadro(0);
  CHECK(e->consultasJugador(1) > 0);
}
