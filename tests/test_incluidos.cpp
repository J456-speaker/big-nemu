#include "doctest.h"
#include "util.h"
#include "audio/Musica.h"
#include "core/Incluidos.h"
#include "library/Biblioteca.h"
#include "settings/Ajustes.h"

TEST_CASE("incluidos: se agregan la primera vez y no regresan si se quitan") {
  CarpetaTemporal t;
  fs::path inc = t.ruta / "Incluidos";
  fs::create_directories(inc / "Musica");
  fs::copy_file(romPrueba("tono.gb"), inc / "juego.gb");
  fs::copy_file(romPrueba("tono.mp3"), inc / "Musica" / fs::u8path(u8"Tema del menú.mp3"));
  escribirTodo(inc / "licencia.txt", {'x'});

  Biblioteca b(t.ruta / "Datos");
  ListaMusica m(t.ruta / "Datos");
  Ajustes a = ajustesPredeterminados();
  CHECK_FALSE(a.incluidosAgregados);

  CHECK(agregarIncluidos(inc, b, m, a));
  CHECK(a.incluidosAgregados);
  CHECK(b.listar("", Orden::Nombre).size() == 1);
  REQUIRE(m.canciones().size() == 1);
  CHECK(m.canciones()[0] == u8"Tema del menú");

  b.eliminar(b.listar("", Orden::Nombre)[0].id);
  CHECK_FALSE(agregarIncluidos(inc, b, m, a));
  CHECK(b.listar("", Orden::Nombre).empty());
}

TEST_CASE("incluidos: sin carpeta no falla") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  ListaMusica m(t.ruta);
  Ajustes a = ajustesPredeterminados();
  CHECK_FALSE(agregarIncluidos(t.ruta / "no-existe", b, m, a));
}

TEST_CASE("ajustes: recuerda que ya se agregaron los incluidos") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  a.incluidosAgregados = true;
  guardarAjustes(t.ruta, a);
  CHECK(cargarAjustes(t.ruta).incluidosAgregados);
}

TEST_CASE("incluidos: al actualizar llega la canción nueva y queda elegida, sin repetir juegos borrados") {
  CarpetaTemporal t;
  fs::path inc = t.ruta / "Incluidos";
  fs::create_directories(inc / "Musica");
  fs::copy_file(romPrueba("tono.gb"), inc / "juego.gb");
  fs::copy_file(romPrueba("tono.mp3"), inc / "Musica" / "Big Nemu - Plaza.mp3");

  Biblioteca b(t.ruta / "Datos");
  ListaMusica m(t.ruta / "Datos");
  Ajustes a = ajustesPredeterminados();
  a.incluidosAgregados = true;  // como quedó la v2.5: ya había agregado sus incluidos
  a.cancion = "Ultra Advance - Tema del menú";

  CHECK(agregarIncluidos(inc, b, m, a));
  CHECK(b.listar("", Orden::Nombre).empty());  // el juego no regresa
  REQUIRE(m.canciones().size() == 1);
  CHECK(m.canciones()[0] == "Big Nemu - Plaza");
  CHECK(a.cancion == "Big Nemu - Plaza");
  CHECK_FALSE(agregarIncluidos(inc, b, m, a));  // solo una vez

  Ajustes otra = ajustesPredeterminados();
  otra.incluidosAgregados = true;
  otra.cancion = "Mi canción";
  ListaMusica m2(t.ruta / "Datos2");
  agregarIncluidos(inc, b, m2, otra);
  CHECK(otra.cancion == "Mi canción");  // si eligió otra canción, se respeta
}

TEST_CASE("ajustes: recuerda la versión de música incluida") {
  CarpetaTemporal t;
  Ajustes a = ajustesPredeterminados();
  a.musicaIncluida = 2;
  guardarAjustes(t.ruta, a);
  CHECK(cargarAjustes(t.ruta).musicaIncluida == 2);
}
