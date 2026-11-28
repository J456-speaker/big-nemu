#pragma once
#include "core/Rom.h"
#include "emu/Nucleo.h"
#include <string>
#include <utility>
#include <vector>

// Datos del programa para la pestaña "Acerca de": pares (etiqueta, valor).
// Filas de "Acerca de". "nucleos" son los núcleos que se encontraron en la carpeta Nucleos.
std::vector<std::pair<std::string, std::string>> infoPrograma(
    const std::vector<std::pair<Consola, InfoNucleo>>& nucleos);

// Convierte una ruta (Windows o Unix, UTF-8) en una URL file:/// para abrirla con el sistema.
std::string urlDeArchivo(const std::string& ruta);
