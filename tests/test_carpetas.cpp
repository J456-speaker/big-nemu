#include "doctest.h"
#include "util.h"
#include <fstream>
#include "library/Biblioteca.h"

TEST_CASE("carpetas: se crean, se guardan en orden aunque estén vacías") {
  CarpetaTemporal t;
  {
    Biblioteca b(t.ruta);
    CHECK(b.crearCarpeta(u8"Pokémon").ok);
    CHECK(b.crearCarpeta("Favoritos").ok);
  }
  Biblioteca b(t.ruta);
  REQUIRE(b.carpetas().size() == 2);
  CHECK(b.carpetas()[0] == u8"Pokémon");
  CHECK(b.carpetas()[1] == "Favoritos");
}

TEST_CASE("carpetas: nombres vacíos o repetidos se rechazan") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  REQUIRE(b.crearCarpeta("RPG").ok);
  auto vacio = b.crearCarpeta("   ");
  CHECK_FALSE(vacio.ok);
  CHECK(vacio.mensaje == "Escribe un nombre para la carpeta.");
  auto repetido = b.crearCarpeta("  rpg ");
  CHECK_FALSE(repetido.ok);
  CHECK(repetido.mensaje == "Ya tienes una carpeta con ese nombre.");
  CHECK(b.crearCarpeta("  Plataformas  ").ok);
  CHECK(b.carpetas().back() == "Plataformas");  // sin espacios de sobra
}

TEST_CASE("carpetas: mover, listar, renombrar y borrar") {
  CarpetaTemporal t;
  std::string idGba, idGb;
  {
    Biblioteca b(t.ruta);
    REQUIRE(b.agregar(romPrueba("hello.gba")).ok);
    REQUIRE(b.agregar(romPrueba("tono.gb")).ok);
    for (const auto& j : b.listar("", Orden::Nombre)) (j.consola == Consola::GBA ? idGba : idGb) = j.id;
    REQUIRE(b.crearCarpeta("Pruebas").ok);
    CHECK(b.moverACarpeta(idGba, "Pruebas"));
    CHECK_FALSE(b.moverACarpeta(idGb, "No existe"));
  }
  Biblioteca b(t.ruta);  // se guardó
  auto en = b.listar("", Orden::Nombre, std::nullopt, std::string("Pruebas"));
  REQUIRE(en.size() == 1);
  CHECK(en[0].id == idGba);
  CHECK(b.listar("", Orden::Nombre).size() == 2);  // "Todos" sigue mostrando todo

  CHECK(b.renombrarCarpeta("Pruebas", "Probados").ok);
  CHECK(b.buscar(idGba)->carpeta == "Probados");
  CHECK_FALSE(b.renombrarCarpeta("Probados", "").ok);

  CHECK(b.borrarCarpeta("Probados"));
  CHECK(b.carpetas().empty());
  CHECK(b.buscar(idGba) != nullptr);  // el juego sigue en la biblioteca
  CHECK(b.buscar(idGba)->carpeta.empty());

  CHECK(b.moverACarpeta(idGb, ""));  // sacar de la carpeta siempre se puede
}

TEST_CASE("carpetas: una biblioteca de la v2.9 sin carpetas se lee igual") {
  CarpetaTemporal t;
  {
    std::ofstream f(t.ruta / "biblioteca.json");
    f << R"({"version":1,"juegos":[{"id":"0000abcd","titulo":"Viejo","consola":"gb","archivo":"0000abcd.gb"}]})";
  }
  Biblioteca b(t.ruta);
  CHECK(b.carpetas().empty());
  REQUIRE(b.buscar("0000abcd"));
  CHECK(b.buscar("0000abcd")->carpeta.empty());
}
