#pragma once
#include <filesystem>
#include <optional>
#include <string>

// Android entrega los archivos elegidos como "content://...": no son rutas normales.
bool esRutaDeContenido(const std::string& ruta);

// Copia "origen" (ruta normal o content://, se lee con SDL) a carpeta/nombre, para que el resto
// del programa lo use como cualquier archivo. "nombre" es el nombre que muestra el celular; si
// viene vacío se usa el del origen. Devuelve la ruta de la copia.
std::optional<std::filesystem::path> copiarEntrante(const std::string& origen, const std::string& nombre,
                                                    const std::filesystem::path& carpeta);
