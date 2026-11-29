#include "doctest.h"
#include "util.h"
#include "audio/Musica.h"
#include "settings/Ajustes.h"

TEST_CASE("música: agregar copia el mp3 a Datos/Musica") {
  CarpetaTemporal t;
  ListaMusica m(t.ruta);
  fs::copy_file(romPrueba("tono.mp3"), t.ruta / fs::u8path(u8"Canción ñ.mp3"));
  auto r = m.agregar(t.ruta / fs::u8path(u8"Canción ñ.mp3"));
  CHECK(r.ok);
  CHECK(r.mensaje == u8"Canción agregada: Canción ñ");
  REQUIRE(m.canciones().size() == 1);
  CHECK(m.canciones()[0] == u8"Canción ñ");
  CHECK(fs::exists(t.ruta / "Musica" / fs::u8path(u8"Canción ñ.mp3")));
}

TEST_CASE("música: rechaza lo que no es mp3") {
  CarpetaTemporal t;
  ListaMusica m(t.ruta);
  escribirTodo(t.ruta / "falso.mp3", std::vector<uint8_t>(3000, 7));
  auto r = m.agregar(t.ruta / "falso.mp3");
  CHECK_FALSE(r.ok);
  CHECK(r.mensaje == "Ese archivo no es un .mp3 que se pueda reproducir.");
  CHECK(m.canciones().empty());
}

TEST_CASE("música: orden, siguiente y quitar") {
  CarpetaTemporal t;
  ListaMusica m(t.ruta);
  fs::copy_file(romPrueba("tono.mp3"), t.ruta / "b.mp3");
  fs::copy_file(romPrueba("tono.mp3"), t.ruta / fs::u8path(u8"Álbum.mp3"));
  m.agregar(t.ruta / "b.mp3");
  m.agregar(t.ruta / fs::u8path(u8"Álbum.mp3"));
  auto c = m.canciones();
  REQUIRE(c.size() == 2);
  CHECK(c[0] == u8"Álbum");
  CHECK(m.siguiente(u8"Álbum") == "b");
  CHECK(m.siguiente("b") == u8"Álbum");
  CHECK(m.siguiente("no-esta") == u8"Álbum");
  m.quitar("b");
  CHECK(m.canciones().size() == 1);
  m.quitar(u8"Álbum");
  CHECK(m.siguiente("") == "");
}

TEST_CASE("música: decodifica todo el mp3") {
  auto c = CancionMp3::abrir(romPrueba("tono.mp3"));
  REQUIRE(c);
  CHECK(c->frecuencia() == 44100);
  CHECK(c->canales() == 2);
  std::vector<float> buf(2 * 4096);
  size_t total = 0, n;
  float maximo = 0;
  while ((n = c->leer(buf.data(), 4096)) > 0) {
    total += n;
    for (size_t i = 0; i < n * 2; ++i) maximo = std::max(maximo, std::abs(buf[i]));
  }
  CHECK(total > 44100 * 19 / 10);
  CHECK(total < 44100 * 22 / 10);
  CHECK(maximo > 0.05f);
}

TEST_CASE("música: abrir archivo inexistente") {
  CHECK_FALSE(CancionMp3::abrir("/no/existe.mp3"));
}

TEST_CASE("musica: al terminar, en modo lista sigue la próxima y en modo repetir vuelve a la misma") {
  CarpetaTemporal t;
  ListaMusica m(t.ruta);
  fs::create_directories(t.ruta / "x");
  for (const char* n : {"a.mp3", "b.mp3"}) {
    fs::copy_file(romPrueba("tono.mp3"), t.ruta / "x" / n);
    REQUIRE(m.agregar(t.ruta / "x" / n).ok);
  }
  CHECK(cancionAlTerminar(m, "a", false) == "b");
  CHECK(cancionAlTerminar(m, "b", false) == "a");  // la lista da la vuelta
  CHECK(cancionAlTerminar(m, "a", true) == "a");
  CHECK(cancionAlTerminar(m, "borrada", true) == "a");  // si ya no está, la primera
}

TEST_CASE("ajustes: recuerda si la música repite la canción") {
  CarpetaTemporal t;
  Ajustes a = ajustesPredeterminados();
  CHECK_FALSE(a.musicaRepetir);  // de fábrica: lista de reproducción
  a.musicaRepetir = true;
  guardarAjustes(t.ruta, a);
  CHECK(cargarAjustes(t.ruta).musicaRepetir);
}
