#include "doctest.h"
#include "emu/Ritmo.h"

TEST_CASE("ritmo: cola en el objetivo no corrige") {
  CHECK(razonFrecuencia(kColaObjetivo) == doctest::Approx(1.0));
}
TEST_CASE("ritmo: cola grande acelera un poco, cola chica frena un poco") {
  CHECK(razonFrecuencia(0.08) > 1.0);
  CHECK(razonFrecuencia(0.02) < 1.0);
}
TEST_CASE("ritmo: la corrección nunca pasa de 0,5%") {
  CHECK(razonFrecuencia(10.0) == doctest::Approx(1.005));
  CHECK(razonFrecuencia(0.0) == doctest::Approx(0.995));
}
TEST_CASE("ritmo: cuadro extra solo con cola casi vacía") {
  CHECK(necesitaCuadroExtra(0.01));
  CHECK_FALSE(necesitaCuadroExtra(kColaObjetivo));
}
