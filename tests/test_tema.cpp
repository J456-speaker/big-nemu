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
