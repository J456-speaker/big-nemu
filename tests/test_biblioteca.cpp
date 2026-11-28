#include "doctest.h"
#include "util.h"
#include "library/Biblioteca.h"
#include <fstream>

TEST_CASE("biblioteca: agregar copia el juego") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  auto r = b.agregar(romPrueba("cpu_instrs.gb"));
  CHECK(r.ok);
  CHECK(r.mensaje == "Agregado: CPU_INSTRS");
  auto l = b.listar("", Orden::Recientes);
  REQUIRE(l.size() == 1);
  CHECK(l[0].id.size() == 8);
  CHECK(fs::exists(b.rutaRom(l[0])));
  CHECK(b.rutaRom(l[0]).parent_path() == t.ruta / "Juegos");
}

TEST_CASE("biblioteca: duplicado con otro nombre no se agrega") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta / "Datos");
  fs::copy_file(romPrueba("hello.gba"), t.ruta / "otro nombre.gba");
  CHECK(b.agregar(romPrueba("hello.gba")).ok);
  auto r = b.agregar(t.ruta / "otro nombre.gba");
  CHECK_FALSE(r.ok);
  CHECK(r.mensaje == "Ese juego ya está en tu biblioteca.");
  CHECK(b.listar("", Orden::Nombre).size() == 1);
}

TEST_CASE("biblioteca: archivo inválido devuelve el error de lectura") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  escribirTodo(t.ruta / "x.gba", std::vector<uint8_t>(400, 1));
  auto r = b.agregar(t.ruta / "x.gba");
  CHECK_FALSE(r.ok);
  CHECK(r.mensaje == "Este archivo no parece ser un juego de GBA, GB, GBC, NES o SNES.");
}

TEST_CASE("biblioteca: persiste entre aperturas") {
  CarpetaTemporal t;
  { Biblioteca b(t.ruta); b.agregar(romPrueba("hello.gba")); }
  Biblioteca b2(t.ruta);
  auto l = b2.listar("", Orden::Nombre);
  REQUIRE(l.size() == 1);
  CHECK(l[0].consola == Consola::GBA);
  CHECK(l[0].agregado > 0);
}

TEST_CASE("biblioteca: recientes ordena por última vez jugado") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  b.agregar(romPrueba("hello.gba"));
  b.agregar(romPrueba("cpu_instrs.gb"));
  auto l = b.listar("", Orden::Nombre);
  REQUIRE(l.size() == 2);
  std::string idHello = l[0].titulo == "CPU_INSTRS" ? l[1].id : l[0].id;
  b.marcarJugado(idHello);
  CHECK(b.listar("", Orden::Recientes)[0].id == idHello);
  CHECK(b.buscar(idHello)->ultimaVez > 0);
}

TEST_CASE("biblioteca: filtro sin distinguir mayúsculas ni acentos") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  b.agregar(romPrueba("cpu_instrs.gb"));
  b.agregar(romPrueba("hello.gba"));
  CHECK(b.listar("cpu", Orden::Nombre).size() == 1);
  CHECK(b.listar("CPU", Orden::Nombre).size() == 1);
  CHECK(b.listar(u8"cpú", Orden::Nombre).size() == 1);
  CHECK(b.listar("zzz", Orden::Nombre).empty());
}

TEST_CASE("biblioteca: eliminar conserva la partida") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  b.agregar(romPrueba("hello.gba"));
  Juego j = b.listar("", Orden::Nombre)[0];
  fs::create_directories(b.rutaPartida(j).parent_path());
  escribirTodo(b.rutaPartida(j), {1, 2, 3});
  b.eliminar(j.id);
  CHECK(b.listar("", Orden::Nombre).empty());
  CHECK_FALSE(fs::exists(b.rutaRom(j)));
  CHECK(fs::exists(b.rutaPartida(j)));
}

TEST_CASE("biblioteca: rutas de partida y estados") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  b.agregar(romPrueba("hello.gba"));
  Juego j = b.listar("", Orden::Nombre)[0];
  CHECK(b.rutaPartida(j) == t.ruta / "Partidas" / (j.id + ".sav"));
  CHECK(b.rutaEstado(j, 3) == t.ruta / "Estados" / (j.id + ".ss3"));
}

TEST_CASE("biblioteca: json dañado se respalda y arranca vacía") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "biblioteca.json"); f << "{basura"; }
  Biblioteca b(t.ruta);
  CHECK(b.listar("", Orden::Nombre).empty());
  CHECK(fs::exists(t.ruta / fs::u8path(u8"biblioteca.json.dañado")));
  CHECK(b.agregar(romPrueba("hello.gba")).ok);
}

TEST_CASE("biblioteca: detecta carpeta de datos sin permiso de escritura") {
  CarpetaTemporal t;
  Biblioteca ok(t.ruta / "Datos");
  CHECK(ok.sePuedeEscribir());
  escribirTodo(t.ruta / "archivo", {1});
  Biblioteca mala(t.ruta / "archivo" / "Datos");  // ruta debajo de un archivo: imposible escribir
  CHECK_FALSE(mala.sePuedeEscribir());
}

TEST_CASE("biblioteca: NES y SNES conservan su consola al releer y se filtran por consola") {
  CarpetaTemporal t;
  {
    Biblioteca b(t.ruta);
    REQUIRE(b.agregar(romPrueba("nestest.nes")).ok);
    REQUIRE(b.agregar(romPrueba("HelloWorld.sfc")).ok);
    REQUIRE(b.agregar(romPrueba("hello.gba")).ok);
  }
  Biblioteca b(t.ruta);
  auto nes = b.listar("", Orden::Nombre, Consola::NES);
  REQUIRE(nes.size() == 1);
  CHECK(nes[0].consola == Consola::NES);
  auto snes = b.listar("", Orden::Nombre, Consola::SNES);
  REQUIRE(snes.size() == 1);
  CHECK(fs::exists(b.rutaRom(snes[0])));
  CHECK(b.rutaRom(snes[0]).extension() == ".sfc");
  CHECK(b.listar("", Orden::Nombre).size() == 3);
}

TEST_CASE("biblioteca: un biblioteca.json de la v2.8 se lee igual") {
  CarpetaTemporal t;
  {
    std::ofstream f(t.ruta / "biblioteca.json");
    f << R"({"version":1,"juegos":[{"id":"0000abcd","titulo":"Viejo","consola":"gbc","archivo":"0000abcd.gbc","agregado":5,"ultimaVez":7}]})";
  }
  Biblioteca b(t.ruta);
  auto l = b.listar("", Orden::Nombre);
  REQUIRE(l.size() == 1);
  CHECK(l[0].consola == Consola::GBC);
  CHECK(l[0].ultimaVez == 7);
}
