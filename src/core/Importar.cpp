#include "core/Importar.h"

#include <algorithm>
#include <cctype>

#include "audio/Musica.h"
#include "library/Biblioteca.h"

namespace fs = std::filesystem;

namespace {
bool pareceDatos(const fs::path& p) {
  std::error_code ec;
  return fs::is_regular_file(p / "biblioteca.json", ec) || fs::is_directory(p / "Juegos", ec);
}

std::string extension(const fs::path& p) {
  std::string e = p.extension().u8string();
  std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return e;
}

// Copia los archivos de origen/sub que no existan en destino/sub. Devuelve cuántos copió.
int copiarFaltantes(const fs::path& origen, const fs::path& destino, const char* sub) {
  std::error_code ec;
  if (!fs::is_directory(origen / sub, ec)) return 0;
  fs::create_directories(destino / sub, ec);
  int n = 0;
  for (const auto& e : fs::directory_iterator(origen / sub, ec)) {
    if (!e.is_regular_file(ec)) continue;
    fs::path d = destino / sub / e.path().filename();
    if (fs::exists(d, ec)) continue;
    if (fs::copy_file(e.path(), d, ec)) n++;
  }
  return n;
}
}  // namespace

ResultadoImportar importarDatosAnteriores(const fs::path& elegida, Biblioteca& b, ListaMusica& m) {
  ResultadoImportar r;
  fs::path origen;
  if (pareceDatos(elegida / "Datos")) origen = elegida / "Datos";
  else if (pareceDatos(elegida)) origen = elegida;
  else return r;

  std::error_code ec;
  if (fs::equivalent(origen, b.carpetaDatos(), ec)) return r;  // es la misma carpeta de este programa
  r.encontrado = true;

  // Partidas, estados y portadas primero: así al agregar el juego ya están en su lugar.
  r.partidas = copiarFaltantes(origen, b.carpetaDatos(), "Partidas") +
               copiarFaltantes(origen, b.carpetaDatos(), "Estados");
  copiarFaltantes(origen, b.carpetaDatos(), "Portadas");

  for (const auto& e : fs::directory_iterator(origen / "Juegos", ec)) {
    if (!e.is_regular_file(ec)) continue;
    size_t antes = b.listar("", Orden::Nombre).size();
    if (b.agregar(e.path()).ok && b.listar("", Orden::Nombre).size() > antes) r.juegos++;
  }
  auto cancionesAntes = m.canciones().size();
  for (const auto& e : fs::directory_iterator(origen / "Musica", ec)) {
    if (e.is_regular_file(ec) && extension(e.path()) == ".mp3") m.agregar(e.path());
  }
  r.canciones = (int)(m.canciones().size() - cancionesAntes);
  return r;
}
