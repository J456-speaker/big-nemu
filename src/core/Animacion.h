#pragma once

// Duración del pulso que sale de un botón al tocarlo, en segundos.
constexpr double kDuracionPulso = 0.35;

// Acerca "actual" a "objetivo" de forma suave (exponencial). "tiempo" es cuánto tarda en
// recorrer casi todo el camino; nunca se pasa del objetivo.
float acercar(float actual, float objetivo, float dt, float tiempo);

// Avance del pulso (0..1) si se tocó en "desde"; negativo si no hay pulso que dibujar.
double progresoPulso(double desde, double ahora);
