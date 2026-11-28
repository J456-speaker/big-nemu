#include "doctest.h"
#include "core/Idioma.h"
#include <cstring>

struct IdiomaTemporal {
  Idioma antes = idiomaActual();
  explicit IdiomaTemporal(Idioma i) { fijarIdioma(i); }
  ~IdiomaTemporal() { fijarIdioma(antes); }
};

TEST_CASE("idioma: español deja el texto igual") {
  IdiomaTemporal i(Idioma::ES);
  CHECK(std::strcmp(T("Ajustes"), "Ajustes") == 0);
  CHECK(Tm("Agregado: CPU_INSTRS") == "Agregado: CPU_INSTRS");
}

TEST_CASE("idioma: inglés traduce textos y mensajes") {
  IdiomaTemporal i(Idioma::EN);
  CHECK(std::string(T("Ajustes")) == "Settings");
  CHECK(std::string(T("Agregar juegos")) == "Add games");
  CHECK(std::string(T("texto sin traducción")) == "texto sin traducción");
  CHECK(Tm("Agregado: CPU_INSTRS") == "Added: CPU_INSTRS");
  CHECK(Tm("Ese juego ya está en tu biblioteca.") == "That game is already in your library.");
  CHECK(resumenJuegos(3, 1, 2) == "Added 3 games, 1 already there, 2 were not games");
  CHECK(resumenCanciones(1, 0) == "Added 1 song");
}

TEST_CASE("idioma: resúmenes en español") {
  IdiomaTemporal i(Idioma::ES);
  CHECK(resumenJuegos(1, 0, 0) == "Se agregó 1 juego");
  CHECK(resumenJuegos(2, 1, 0) == "Se agregaron 2 juegos, 1 ya estaba");
  CHECK(resumenCanciones(2, 1) == u8"Se agregaron 2 canciones, 1 no era .mp3");
}

TEST_CASE("idioma: códigos") {
  CHECK(idiomaDeCodigo("en") == Idioma::EN);
  CHECK(idiomaDeCodigo("xx") == Idioma::ES);
  CHECK(std::string(codigoDeIdioma(Idioma::EN)) == "en");
}

TEST_CASE("idioma: mensaje de quitar juego") {
  IdiomaTemporal i(Idioma::EN);
  CHECK(Tm(u8"Se quitó MICROCITY de la biblioteca.") == "Removed MICROCITY from the library.");
}

TEST_CASE("idioma: los errores de los núcleos se traducen") {
  fijarIdioma(Idioma::EN);
  CHECK(Tm("No se encontró el núcleo snes9x_libretro.dll.") == "Core not found: snes9x_libretro.dll.");
  CHECK(Tm("El núcleo no pudo abrir este juego.") == "The core couldn't open this game.");
  fijarIdioma(Idioma::ES);
}
