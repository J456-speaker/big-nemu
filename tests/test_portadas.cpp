#include "doctest.h"
#include "util.h"
#include "library/Biblioteca.h"
#include "settings/Ajustes.h"

static std::string agregarHello(Biblioteca& b) {
  b.agregar(romPrueba("hello.gba"));
  return b.listar("", Orden::Nombre)[0].id;
}

TEST_CASE("portadas: poner una PNG y una JPG") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  std::string id = agregarHello(b);
  CHECK(b.rutaPortada(*b.buscar(id)).empty());
  auto r = b.ponerPortada(id, romPrueba("portada.png"));
  CHECK(r.ok);
  CHECK(r.mensaje == "Portada guardada.");
  fs::path p = b.rutaPortada(*b.buscar(id));
  CHECK(p == t.ruta / "Portadas" / (id + ".png"));
  CHECK(fs::exists(p));
  // Cambiar a JPG reemplaza la anterior
  CHECK(b.ponerPortada(id, romPrueba("portada.jpg")).ok);
  CHECK(b.rutaPortada(*b.buscar(id)).extension() == ".jpg");
  CHECK_FALSE(fs::exists(p));
}

TEST_CASE("portadas: rechaza lo que no es imagen") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  std::string id = agregarHello(b);
  escribirTodo(t.ruta / "falsa.png", std::vector<uint8_t>(500, 3));
  auto r = b.ponerPortada(id, t.ruta / "falsa.png");
  CHECK_FALSE(r.ok);
  CHECK(r.mensaje == "Esa imagen no se puede usar. Elige un archivo PNG o JPG.");
  CHECK(b.rutaPortada(*b.buscar(id)).empty());
}

TEST_CASE("portadas: quitar") {
  CarpetaTemporal t;
  Biblioteca b(t.ruta);
  std::string id = agregarHello(b);
  b.ponerPortada(id, romPrueba("portada.png"));
  b.quitarPortada(id);
  CHECK(b.rutaPortada(*b.buscar(id)).empty());
}

TEST_CASE("ajustes: recuerda el idioma") {
  CarpetaTemporal t;
  auto a = ajustesPredeterminados();
  CHECK(a.idioma == "es");
  a.idioma = "en";
  guardarAjustes(t.ruta, a);
  CHECK(cargarAjustes(t.ruta).idioma == "en");
}

TEST_CASE("portadas: se recuerdan al volver a abrir") {
  CarpetaTemporal t;
  std::string id;
  {
    Biblioteca b(t.ruta);
    id = agregarHello(b);
    b.ponerPortada(id, romPrueba("portada.jpg"));
  }
  Biblioteca b2(t.ruta);
  CHECK(b2.rutaPortada(*b2.buscar(id)).extension() == ".jpg");
}
