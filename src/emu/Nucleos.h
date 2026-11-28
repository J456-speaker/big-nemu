#pragma once
#include <filesystem>

#include "core/Rom.h"

// Nombre del archivo del núcleo libretro de cada consola, sin extensión ("mgba_libretro").
const char* archivoNucleo(Consola c);

// En Android los núcleos viajan dentro del APK como librerías: "libmgba_libretro.so".
const char* nombreLibreriaAndroid(Consola c);

// Ruta completa del núcleo dentro de "carpeta", con la extensión de la plataforma.
std::filesystem::path rutaNucleo(const std::filesystem::path& carpeta, Consola c);
