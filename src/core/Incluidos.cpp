#include "core/Incluidos.h"

#include <algorithm>
#include <cctype>

#include "audio/Musica.h"
#include "library/Biblioteca.h"
#include "settings/Ajustes.h"

namespace fs = std::filesystem;

namespace {
std::string extension(const fs::path& p) {
  std::string e = p.extension().u8string();
  std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return e;
}
}  // namespace

// Sube cuando cambia la canción incluida, para que también llegue a quien actualiza.
constexpr int kMusicaIncluida = 2;
const char* kCancionAnterior = u8"Ultra Advance - Tema del menú";

bool agregarIncluidos(const fs::path& carpeta, Biblioteca& b, ListaMusica& m, Ajustes& a) {
  if (a.incluidosAgregados && a.musicaIncluida >= kMusicaIncluida) return false;
  std::error_code ec;
  if (!fs::is_directory(carpeta, ec)) return false;
  bool algo = false;
  if (!a.incluidosAgregados) {
    for (const auto& e : fs::directory_iterator(carpeta, ec)) {
      std::string x = extension(e.path());
      if (e.is_regular_file(ec) && (x == ".gb" || x == ".gbc" || x == ".gba")) algo |= b.agregar(e.path()).ok;
    }
  }
  if (a.musicaIncluida < kMusicaIncluida) {
    bool cambiarCancion = a.cancion.empty() || a.cancion == kCancionAnterior;
    for (const auto& e : fs::directory_iterator(carpeta / "Musica", ec)) {
      if (!e.is_regular_file(ec) || extension(e.path()) != ".mp3") continue;
      if (m.agregar(e.path()).ok) {
        algo = true;
        if (cambiarCancion) a.cancion = e.path().stem().u8string();
      }
    }
  }
  a.incluidosAgregados = true;
  a.musicaIncluida = kMusicaIncluida;
  return algo;
}
