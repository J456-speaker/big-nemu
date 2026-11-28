#include "doctest.h"
#include "util.h"
#include "core/Entrante.h"

TEST_CASE("entrante: copia un archivo con el nombre que da el celular") {
  CarpetaTemporal t;
  escribirTodo(t.ruta / "msf%3A1234", {1, 2, 3});
  auto p = copiarEntrante((t.ruta / "msf%3A1234").u8string(), u8"Mi Juego ñ.sfc", t.ruta / "entrante");
  REQUIRE(p);
  CHECK(p->filename().u8string() == u8"Mi Juego ñ.sfc");
  CHECK(leerTodo(*p) == std::vector<uint8_t>{1, 2, 3});
}

TEST_CASE("entrante: un nombre con barras no se sale de la carpeta y uno vacío usa el original") {
  CarpetaTemporal t;
  escribirTodo(t.ruta / "juego.gba", {7});
  auto p = copiarEntrante((t.ruta / "juego.gba").u8string(), "../../malo/x.gba", t.ruta / "entrante");
  REQUIRE(p);
  CHECK(p->parent_path() == t.ruta / "entrante");
  CHECK(p->filename().u8string() == "x.gba");
  auto q = copiarEntrante((t.ruta / "juego.gba").u8string(), "", t.ruta / "entrante");
  REQUIRE(q);
  CHECK(q->filename().u8string() == "juego.gba");
  CHECK_FALSE(copiarEntrante((t.ruta / "no-existe").u8string(), "a.gba", t.ruta / "entrante"));
}

TEST_CASE("entrante: solo las rutas content:// necesitan copiarse") {
  CHECK(esRutaDeContenido("content://com.android.providers.downloads.documents/document/1"));
  CHECK_FALSE(esRutaDeContenido("/storage/emulated/0/Download/juego.gba"));
  CHECK_FALSE(esRutaDeContenido("C:\\\\Juegos\\\\a.gba"));
}
