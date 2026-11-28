#include "doctest.h"
#include "emu/Nucleo.h"
#include "input/Tactil.h"

namespace {
const BotonTactil* buscar(const std::vector<BotonTactil>& v, const std::string& n) {
  for (const auto& b : v)
    if (b.nombre == n) return &b;
  return nullptr;
}
}  // namespace

TEST_CASE("tactil: un dedo sobre A da A y dos dedos dan la suma") {
  auto d = distribucionTactil(Consola::GBA, 2400, 1080, 2.75f);
  const BotonTactil* a = buscar(d, "A");
  const BotonTactil* start = buscar(d, "Start");
  REQUIRE(a);
  REQUIRE(start);
  CHECK(botonesTactiles(d, {{a->cx, a->cy}}) == Boton::A);
  CHECK(botonesTactiles(d, {{a->cx, a->cy}, {start->cx, start->cy}}) == (Boton::A | Boton::Start));
  CHECK(botonesTactiles(d, {}) == 0);
}

TEST_CASE("tactil: la cruceta acepta diagonales y el centro no aprieta nada") {
  auto d = distribucionTactil(Consola::SNES, 1280, 720, 1.5f);
  const BotonTactil* c = buscar(d, "Cruceta");
  REQUIRE(c);
  float r = c->radio * 0.7f;
  CHECK(botonesTactiles(d, {{c->cx + r * 0.7f, c->cy - r * 0.7f}}) == (Boton::Arriba | Boton::Derecha));
  CHECK(botonesTactiles(d, {{c->cx - r, c->cy}}) == Boton::Izquierda);
  CHECK(botonesTactiles(d, {{c->cx, c->cy + r}}) == Boton::Abajo);
  CHECK(botonesTactiles(d, {{c->cx, c->cy}}) == 0);
}

TEST_CASE("tactil: cada consola tiene sus botones") {
  CHECK_FALSE(buscar(distribucionTactil(Consola::NES, 2400, 1080, 2.75f), "L"));
  CHECK_FALSE(buscar(distribucionTactil(Consola::GB, 2400, 1080, 2.75f), "R"));
  CHECK(buscar(distribucionTactil(Consola::GBA, 2400, 1080, 2.75f), "L"));
  auto snes = distribucionTactil(Consola::SNES, 2400, 1080, 2.75f);
  for (const char* n : {"A", "B", "X", "Y", "L", "R", "Start", "Select", "Cruceta"}) CHECK(buscar(snes, n));
}

TEST_CASE("tactil: los botones caben en la pantalla y no se pisan") {
  for (auto [w, h, dpi] : {std::tuple{1280.f, 720.f, 1.5f}, std::tuple{2400.f, 1080.f, 2.75f},
                           std::tuple{1080.f, 2400.f, 2.75f}}) {
    CAPTURE(w);
    auto d = distribucionTactil(Consola::SNES, w, h, dpi);
    for (size_t i = 0; i < d.size(); ++i) {
      CHECK(d[i].cx - d[i].radio >= 0);
      CHECK(d[i].cx + d[i].radio <= w);
      CHECK(d[i].cy - d[i].radio >= 0);
      CHECK(d[i].cy + d[i].radio <= h);
      for (size_t k = i + 1; k < d.size(); ++k) {
        float dx = d[i].cx - d[k].cx, dy = d[i].cy - d[k].cy;
        CHECK_MESSAGE(dx * dx + dy * dy >= (d[i].radio + d[k].radio) * (d[i].radio + d[k].radio) * 0.98f,
                      d[i].nombre << " pisa " << d[k].nombre);
      }
    }
  }
}
