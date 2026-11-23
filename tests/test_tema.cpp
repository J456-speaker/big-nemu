#include "doctest.h"
#include "util.h"
#include "settings/TemaConfig.h"

TEST_CASE("tema: claves parciales") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "tema.json"); f << R"({"texto":"#FF0000","pixelado":true,"acento":"#11223380","boton":"rojo"})"; }
  auto c = leerConfigTema(t.ruta / "tema.json");
  ConfigTema d;
  CHECK(c.colores.texto == 0xFF0000FF);
  CHECK(c.colores.acento == 0x11223380);
  CHECK(c.colores.boton == d.colores.boton);
  CHECK(c.colores.panel == d.colores.panel);
  CHECK(c.pixelado);
  CHECK(c.tamFuente == 18);
}

TEST_CASE("tema: json inválido o ausente da predeterminados") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "tema.json"); f << "{{"; }
  ConfigTema d;
  auto c = leerConfigTema(t.ruta / "tema.json");
  CHECK(c.colores.texto == d.colores.texto);
  CHECK_FALSE(c.pixelado);
  auto c2 = leerConfigTema(t.ruta / "no.json");
  CHECK(c2.tamFuente == 18);
}

TEST_CASE("tema: lista los fondos de la carpeta Fondos en orden") {
  CarpetaTemporal t;
  fs::create_directories(t.ruta / "Fondos");
  escribirTodo(t.ruta / "Fondos" / "Zeta.png", {1});
  escribirTodo(t.ruta / "Fondos" / fs::u8path(u8"Árbol.png"), {1});
  escribirTodo(t.ruta / "Fondos" / "notas.txt", {1});
  escribirTodo(t.ruta / "fondo.png", {1});
  auto f = listarFondos(t.ruta);
  REQUIRE(f.size() == 2);
  CHECK(f[0].stem().u8string() == u8"Árbol");
  CHECK(f[1].stem().u8string() == "Zeta");
}

TEST_CASE("tema: sin carpeta Fondos usa fondo.png") {
  CarpetaTemporal t;
  CHECK(listarFondos(t.ruta).empty());
  escribirTodo(t.ruta / "fondo.png", {1});
  auto f = listarFondos(t.ruta);
  REQUIRE(f.size() == 1);
  CHECK(f[0].filename() == "fondo.png");
}

TEST_CASE("tema: siguiente fondo da la vuelta") {
  std::vector<fs::path> f = {"a.png", "b.png", "c.png"};
  CHECK(indiceSiguienteFondo(f, "a") == 1);
  CHECK(indiceSiguienteFondo(f, "c") == 0);
  CHECK(indiceSiguienteFondo(f, "no-existe") == 0);
  CHECK(indiceFondo(f, "b") == 1);
  CHECK(indiceFondo(f, "") == 0);
}

TEST_CASE("tema: un nombre corto va antes que sus variantes") {
  CarpetaTemporal t;
  fs::create_directories(t.ruta / "Fondos");
  escribirTodo(t.ruta / "Fondos" / "Controles Mosaico.png", {1});
  escribirTodo(t.ruta / "Fondos" / "Controles.png", {1});
  auto f = listarFondos(t.ruta);
  REQUIRE(f.size() == 2);
  CHECK(f[0].stem().u8string() == "Controles");
}
