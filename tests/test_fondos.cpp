#include "doctest.h"
#include "util.h"
#include "core/Fondos.h"
#include "core/Imagen.h"

TEST_CASE("fondos: junta los del tema y los propios en orden") {
  CarpetaTemporal t;
  fs::create_directories(t.ruta / "Tema" / "Fondos");
  fs::create_directories(t.ruta / "Datos" / "Fondos");
  escribirTodo(t.ruta / "Tema" / "Fondos" / "Cartuchos.png", {1});
  escribirTodo(t.ruta / "Datos" / "Fondos" / "Mi foto.jpg", {1});
  escribirTodo(t.ruta / "Datos" / "Fondos" / "Animado.gif", {1});
  escribirTodo(t.ruta / "Datos" / "Fondos" / "notas.txt", {1});
  auto f = listarTodosLosFondos(t.ruta / "Tema", t.ruta / "Datos" / "Fondos");
  REQUIRE(f.size() == 3);
  CHECK(f[0].ruta.stem() == "Animado");
  CHECK(f[0].propio);
  CHECK(f[1].ruta.stem() == "Cartuchos");
  CHECK_FALSE(f[1].propio);
  CHECK(f[2].ruta.stem() == "Mi foto");
}

TEST_CASE("fondos: agregar uno propio y quitarlo") {
  CarpetaTemporal t;
  fs::path propios = t.ruta / "Datos" / "Fondos";
  fs::copy_file(romPrueba("portada.jpg"), t.ruta / fs::u8path(u8"Mi playa ñ.jpg"));
  auto r = agregarFondoPropio(propios, t.ruta / fs::u8path(u8"Mi playa ñ.jpg"));
  CHECK(r.ok);
  CHECK(r.nombre == u8"Mi playa ñ");
  CHECK(r.mensaje == "Fondo agregado.");
  CHECK(fs::exists(propios / fs::u8path(u8"Mi playa ñ.jpg")));
  quitarFondoPropio(propios, u8"Mi playa ñ");
  CHECK(listarTodosLosFondos(t.ruta / "no-tema", propios).empty());
}

TEST_CASE("fondos: GIF animado se acepta y rechaza lo que no es imagen") {
  CarpetaTemporal t;
  fs::path propios = t.ruta / "Fondos";
  CHECK(agregarFondoPropio(propios, romPrueba("animado.gif")).ok);
  escribirTodo(t.ruta / "falso.png", std::vector<uint8_t>(300, 9));
  auto r = agregarFondoPropio(propios, t.ruta / "falso.png");
  CHECK_FALSE(r.ok);
  CHECK(r.mensaje == "Esa imagen no se puede usar. Elige un archivo PNG, JPG o GIF.");
}

TEST_CASE("fondos: decodifica los cuadros de un GIF") {
  auto bytes = leerTodo(romPrueba("animado.gif"));
  CHECK(esImagenValida(bytes.data(), bytes.size()));
  int w = 0, h = 0;
  std::vector<CuadroGif> c;
  REQUIRE(decodificarGif(bytes, w, h, c));
  CHECK(w == 32);
  CHECK(h == 18);
  REQUIRE(c.size() == 3);
  CHECK(c[0].ms == 100);
  CHECK(c[2].ms == 300);
  CHECK(c[0].rgba.size() == 32u * 18u * 4u);
  CHECK(c[0].rgba[0] == 255);  // primer cuadro rojo
  CHECK(c[1].rgba[1] == 255);  // segundo verde
}

TEST_CASE("transición: empieza en 0, termina en 1 y frena al final") {
  CHECK(progresoTransicion(0, 0.45) == doctest::Approx(0));
  CHECK(progresoTransicion(0.45, 0.45) == doctest::Approx(1));
  CHECK(progresoTransicion(2, 0.45) == doctest::Approx(1));
  CHECK(progresoTransicion(-1, 0.45) == doctest::Approx(0));
  CHECK(progresoTransicion(0.225, 0.45) > 0.8);  // a mitad de tiempo ya recorrió la mayor parte
}

TEST_CASE("datos: se mudan a la carpeta con el nombre nuevo") {
  CarpetaTemporal t;
  fs::path vieja = t.ruta / "Game Boy Ultra Advance", nueva = t.ruta / "GBUA Emulator";
  fs::create_directories(vieja / "Partidas");
  escribirTodo(vieja / "Partidas" / "x.sav", {1, 2});
  CHECK(migrarCarpetaDatos(vieja, nueva));
  CHECK(fs::exists(nueva / "Partidas" / "x.sav"));
  CHECK_FALSE(fs::exists(vieja));
  CHECK_FALSE(migrarCarpetaDatos(vieja, nueva));  // ya no hay nada que mover
}

TEST_CASE("datos: no pisa una carpeta nueva que ya existe") {
  CarpetaTemporal t;
  fs::path vieja = t.ruta / "viejo", nueva = t.ruta / "nuevo";
  fs::create_directories(vieja);
  fs::create_directories(nueva);
  escribirTodo(nueva / "ajustes.json", {'{', '}'});
  CHECK_FALSE(migrarCarpetaDatos(vieja, nueva));
  CHECK(fs::exists(vieja));
}
