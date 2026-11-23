#pragma once
#include <string>
#include <utility>
#include <vector>

// Datos del programa para la pestaña "Acerca de": pares (etiqueta, valor).
std::vector<std::pair<std::string, std::string>> infoPrograma();

// Convierte una ruta (Windows o Unix, UTF-8) en una URL file:/// para abrirla con el sistema.
std::string urlDeArchivo(const std::string& ruta);
