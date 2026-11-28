#include "core/Entrante.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

#include <fstream>

namespace fs = std::filesystem;

bool esRutaDeContenido(const std::string& ruta) { return ruta.rfind("content://", 0) == 0; }

std::optional<fs::path> copiarEntrante(const std::string& origen, const std::string& nombre, const fs::path& carpeta) {
  size_t tam = 0;
  void* datos = SDL_LoadFile(origen.c_str(), &tam);
  if (!datos) return std::nullopt;
  // Solo el último pedazo del nombre: nada de subir carpetas con "../"
  std::string n = nombre.empty() ? origen : nombre;
  size_t barra = n.find_last_of("/\\\\");
  if (barra != std::string::npos) n = n.substr(barra + 1);
  if (n.empty() || n == "." || n == "..") n = "archivo";
  std::error_code ec;
  fs::create_directories(carpeta, ec);
  fs::path destino = carpeta / fs::u8path(n);
  bool ok;
  {
    std::ofstream f(destino, std::ios::binary | std::ios::trunc);
    f.write(static_cast<const char*>(datos), (std::streamsize)tam);
    ok = (bool)f;
  }
  SDL_free(datos);
  if (!ok) return std::nullopt;
  return destino;
}
