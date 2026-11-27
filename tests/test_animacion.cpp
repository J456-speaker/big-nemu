#include "doctest.h"
#include "core/Animacion.h"

TEST_CASE("animacion: acercar llega suave al objetivo sin pasarse") {
  float v = 0;
  v = acercar(v, 1, 0.016f, 0.12f);
  CHECK(v > 0.05f);
  CHECK(v < 0.5f);  // el primer cuadro no salta de golpe
  for (int i = 0; i < 60; ++i) v = acercar(v, 1, 0.016f, 0.12f);
  CHECK(v == doctest::Approx(1).epsilon(0.01));
  CHECK(acercar(0.5f, 0, 10.f, 0.12f) == 0);   // un cuadro muy largo no se pasa
  CHECK(acercar(0.3f, 1, 0.f, 0.12f) == 0.3f);  // sin tiempo no cambia
}

TEST_CASE("animacion: el pulso al tocar va de 0 a 1 y después termina") {
  CHECK(progresoPulso(-1, 5.0) < 0);           // nunca se tocó
  CHECK(progresoPulso(5.0, 5.0) == 0);
  CHECK(progresoPulso(5.0, 5.0 + kDuracionPulso / 2) == doctest::Approx(0.5));
  CHECK(progresoPulso(5.0, 5.0 + kDuracionPulso + 0.01) < 0);
}
