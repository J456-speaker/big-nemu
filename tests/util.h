#pragma once
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <random>
namespace fs = std::filesystem;
inline fs::path romPrueba(const char* nombre) { return fs::path(PRUEBAS_ROMS) / nombre; }
inline std::vector<uint8_t> leerTodo(const fs::path& p) {
  std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}};
}
inline void escribirTodo(const fs::path& p, const std::vector<uint8_t>& d) {
  std::ofstream f(p, std::ios::binary); f.write((const char*)d.data(), d.size());
}
// Carpeta temporal única que se borra al salir; incluye acentos para probar rutas UTF-8
struct CarpetaTemporal {
  fs::path ruta;
  CarpetaTemporal() {
    std::random_device rd;
    ruta = fs::temp_directory_path() / fs::u8path(u8"prueba Ramírez ñ " + std::to_string(rd()));
    fs::create_directories(ruta);
  }
  ~CarpetaTemporal() { std::error_code ec; fs::remove_all(ruta, ec); }
};
