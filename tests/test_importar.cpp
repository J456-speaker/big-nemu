#include "doctest.h"
#include "util.h"
#include "audio/Musica.h"
#include "core/Importar.h"
#include "library/Biblioteca.h"

namespace {
// Arma una carpeta como la de GBUA v2.5: <programa>/Datos con un juego, su partida, un estado,
// una portada y una canción.
fs::path armarVersionVieja(const fs::path& raiz, std::string& id) {
  fs::path datos = raiz / "GBUA Emulator" / "Datos";
  Biblioteca vieja(datos);
  REQUIRE(vieja.agregar(romPrueba("tono.gb")).ok);
  const Juego j = vieja.listar("", Orden::Nombre)[0];
  id = j.id;
  fs::create_directories(datos / "Partidas");
  fs::create_directories(datos / "Estados");
  escribirTodo(vieja.rutaPartida(j), {1, 2, 3});
  escribirTodo(vieja.rutaEstado(j, 2), {4, 5});
  REQUIRE(vieja.ponerPortada(j.id, romPrueba("portada.png")).ok);
  ListaMusica mv(datos);
  REQUIRE(mv.agregar(romPrueba("tono.mp3")).ok);
  return raiz / "GBUA Emulator";
}
}  // namespace

TEST_CASE("importar: trae juegos, partidas, estados, portadas y canciones de la carpeta del programa viejo") {
  CarpetaTemporal t;
  std::string id;
  fs::path programaViejo = armarVersionVieja(t.ruta, id);

  Biblioteca b(t.ruta / "Nuevo" / "Datos");
  ListaMusica m(t.ruta / "Nuevo" / "Datos");
  ResultadoImportar r = importarDatosAnteriores(programaViejo, b, m);  // se elige la carpeta del programa
  CHECK(r.encontrado);
  CHECK(r.juegos == 1);
  CHECK(r.canciones == 1);
  REQUIRE(b.buscar(id));
  CHECK(leerTodo(b.rutaPartida(*b.buscar(id))) == std::vector<uint8_t>{1, 2, 3});
  CHECK(leerTodo(b.rutaEstado(*b.buscar(id), 2)) == std::vector<uint8_t>{4, 5});

  Biblioteca recargada(t.ruta / "Nuevo" / "Datos");  // la portada se ve al recargar la biblioteca
  CHECK_FALSE(recargada.rutaPortada(*recargada.buscar(id)).empty());
  CHECK(m.canciones().size() == 1);
}

TEST_CASE("importar: también sirve eligiendo la carpeta Datos, y no pisa partidas nuevas") {
  CarpetaTemporal t;
  std::string id;
  fs::path programaViejo = armarVersionVieja(t.ruta, id);

  Biblioteca b(t.ruta / "Nuevo");
  ListaMusica m(t.ruta / "Nuevo");
  REQUIRE(b.agregar(romPrueba("tono.gb")).ok);
  fs::create_directories(t.ruta / "Nuevo" / "Partidas");
  escribirTodo(b.rutaPartida(*b.buscar(id)), {9, 9});

  ResultadoImportar r = importarDatosAnteriores(programaViejo / "Datos", b, m);
  CHECK(r.encontrado);
  CHECK(r.juegos == 0);  // ya estaba
  CHECK(leerTodo(b.rutaPartida(*b.buscar(id))) == std::vector<uint8_t>{9, 9});  // la nueva se respeta
}

TEST_CASE("importar: una carpeta cualquiera no hace nada") {
  CarpetaTemporal t;
  fs::create_directories(t.ruta / "Fotos");
  Biblioteca b(t.ruta / "Nuevo");
  ListaMusica m(t.ruta / "Nuevo");
  CHECK_FALSE(importarDatosAnteriores(t.ruta / "Fotos", b, m).encontrado);
  CHECK_FALSE(importarDatosAnteriores(t.ruta / "Nuevo", b, m).encontrado);  // la misma carpeta de datos
}
