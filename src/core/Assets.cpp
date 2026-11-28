#include "core/Assets.h"

#include <fstream>

namespace fs = std::filesystem;

int copiarAssets(const std::vector<std::string>& lista,
                 const std::function<std::optional<std::vector<uint8_t>>(const std::string&)>& leer,
                 const fs::path& destino, const std::string& version) {
  std::error_code ec;
  {
    std::ifstream f(destino / ".version");
    std::string actual;
    if (f && std::getline(f, actual) && actual == version) return 0;
  }
  int copiados = 0;
  for (const auto& r : lista) {
    if (r.empty()) continue;
    auto datos = leer(r);
    if (!datos) continue;
    fs::path p = destino / fs::u8path(r);
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) continue;
    f.write(reinterpret_cast<const char*>(datos->data()), (std::streamsize)datos->size());
    if (f) copiados++;
  }
  std::ofstream v(destino / ".version", std::ios::trunc);
  v << version;
  return copiados;
}
