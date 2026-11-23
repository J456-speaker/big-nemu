#pragma once
#include <string>

enum class Idioma { ES, EN };

void fijarIdioma(Idioma i);
Idioma idiomaActual();
Idioma idiomaDeCodigo(const std::string& codigo);  // "es" / "en"; otro → ES
const char* codigoDeIdioma(Idioma i);

// Traduce un texto escrito en español al idioma actual (si no hay traducción, lo deja igual).
const char* T(const char* es);
// Igual, para mensajes armados con un prefijo conocido ("Agregado: Juego").
std::string Tm(const std::string& es);
// Resúmenes con cantidades.
std::string resumenJuegos(int agregados, int yaEstaban, int malos);
std::string resumenCanciones(int agregadas, int malas);
