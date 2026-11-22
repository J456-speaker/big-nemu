#pragma once
// Control del ritmo del audio: mantiene la cola cerca de kColaObjetivo segundos
// ajustando muy poco la velocidad de reproducción, sin vaciar la cola de golpe.
constexpr double kColaObjetivo = 0.05;
constexpr double kColaMinima = 0.02;
constexpr double kColaEmergencia = 0.30;

double razonFrecuencia(double segundosEnCola);
bool necesitaCuadroExtra(double segundosEnCola);
