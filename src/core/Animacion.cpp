#include "core/Animacion.h"

#include <cmath>

float acercar(float actual, float objetivo, float dt, float tiempo) {
  if (dt <= 0) return actual;
  float k = 1.f - std::exp(-dt * 4.6f / tiempo);  // ~99 % del camino en "tiempo"
  float v = actual + (objetivo - actual) * k;
  if (std::fabs(objetivo - v) < 0.002f || k >= 0.999f) return objetivo;
  return v;
}

double progresoPulso(double desde, double ahora) {
  if (desde < 0) return -1;
  double p = (ahora - desde) / kDuracionPulso;
  return (p < 0 || p > 1) ? -1 : p;
}
