#include "settings/TemaConfig.h"

#include <algorithm>
#include <fstream>
#include <string>

#include "core/Texto.h"
#include "json.hpp"

namespace {
bool leerColor(const nlohmann::json& j, const char* clave, uint32_t& destino) {
  if (!j.contains(clave) || !j[clave].is_string()) return false;
  std::string s = j[clave].get<std::string>();
  if (s.empty() || s[0] != '#' || (s.size() != 7 && s.size() != 9)) return false;
  if (s.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return false;
  uint32_t v = (uint32_t)std::stoul(s.substr(1), nullptr, 16);
  destino = s.size() == 7 ? (v << 8) | 0xFF : v;
  return true;
}
}  // namespace

ConfigTema leerConfigTema(const std::filesystem::path& archivoJson) {
  ConfigTema c;
  std::ifstream f(archivoJson);
  if (!f) return c;
  try {
    auto j = nlohmann::json::parse(f);
    leerColor(j, "texto", c.colores.texto);
    leerColor(j, "texto-secundario", c.colores.textoSecundario);
    leerColor(j, "acento", c.colores.acento);
    leerColor(j, "boton", c.colores.boton);
    leerColor(j, "boton-encima", c.colores.botonEncima);
    leerColor(j, "panel", c.colores.panel);
    if (j.contains("pixelado") && j["pixelado"].is_boolean()) c.pixelado = j["pixelado"].get<bool>();
    if (j.contains(u8"tamaño-fuente") && j[u8"tamaño-fuente"].is_number_integer())
      c.tamFuente = std::clamp(j[u8"tamaño-fuente"].get<int>(), 10, 48);
  } catch (...) {
    return ConfigTema{};
  }
  return c;
}

std::vector<std::filesystem::path> listarFondos(const std::filesystem::path& carpeta) {
  namespace fs = std::filesystem;
  std::vector<fs::path> out;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(carpeta / "Fondos", ec)) {
    std::string ext = e.path().extension().u8string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (e.is_regular_file(ec) && ext == ".png") out.push_back(e.path());
  }
  std::sort(out.begin(), out.end(), [](const fs::path& a, const fs::path& b) {
    return normalizarTexto(a.filename().u8string()) < normalizarTexto(b.filename().u8string());
  });
  if (out.empty() && fs::exists(carpeta / "fondo.png", ec)) out.push_back(carpeta / "fondo.png");
  return out;
}

size_t indiceFondo(const std::vector<std::filesystem::path>& f, const std::string& nombre) {
  for (size_t i = 0; i < f.size(); ++i)
    if (f[i].stem().u8string() == nombre) return i;
  return 0;
}

size_t indiceSiguienteFondo(const std::vector<std::filesystem::path>& f, const std::string& nombre) {
  if (f.empty()) return 0;
  for (size_t i = 0; i < f.size(); ++i)
    if (f[i].stem().u8string() == nombre) return (i + 1) % f.size();
  return 0;
}
