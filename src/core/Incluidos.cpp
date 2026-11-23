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

bool agregarIncluidos(const fs::path& carpeta, Biblioteca& b, ListaMusica& m, Ajustes& a) {
  if (a.incluidosAgregados) return false;
  std::error_code ec;
  if (!fs::is_directory(carpeta, ec)) return false;
  bool algo = false;
  for (const auto& e : fs::directory_iterator(carpeta, ec)) {
    std::string x = extension(e.path());
    if (e.is_regular_file(ec) && (x == ".gb" || x == ".gbc" || x == ".gba")) algo |= b.agregar(e.path()).ok;
  }
  for (const auto& e : fs::directory_iterator(carpeta / "Musica", ec)) {
    if (e.is_regular_file(ec) && extension(e.path()) == ".mp3") algo |= m.agregar(e.path()).ok;
  }
  a.incluidosAgregados = true;
  return algo;
}
