#include "library/Biblioteca.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>

#include "json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

int64_t ahora() {
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

// Minúsculas y sin acentos (Latín-1 en UTF-8) para buscar.
std::string normalizar(const std::string& s) {
  static const char* kMapa =  // para U+00C0..U+00FF
      "aaaaaaaceeeeiiii"
      "dnooooo*ouuuuyps"
      "aaaaaaaceeeeiiii"
      "dnooooo/ouuuuypy";
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    unsigned char c = s[i];
    if (c == 0xC3 && i + 1 < s.size()) {
      unsigned char d = s[i + 1];
      if (d >= 0x80 && d <= 0xBF) {
        out.push_back(kMapa[d - 0x80]);
        ++i;
        continue;
      }
    }
    out.push_back((char)std::tolower(c));
  }
  return out;
}

const char* claveConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "gba";
    case Consola::GBC: return "gbc";
    default: return "gb";
  }
}

Consola consolaDeClave(const std::string& s) {
  if (s == "gba") return Consola::GBA;
  if (s == "gbc") return Consola::GBC;
  return Consola::GB;
}

}  // namespace

Biblioteca::Biblioteca(fs::path datos) : datos_(std::move(datos)) {
  std::error_code ec;
  fs::create_directories(datos_ / "Juegos", ec);
  fs::create_directories(datos_ / "Partidas", ec);
  fs::create_directories(datos_ / "Estados", ec);
  cargar();
}

void Biblioteca::cargar() {
  juegos_.clear();
  fs::path archivo = datos_ / "biblioteca.json";
  if (!fs::exists(archivo)) return;
  try {
    std::ifstream f(archivo);
    json j = json::parse(f);
    for (const auto& e : j.at("juegos")) {
      Juego g;
      g.id = e.at("id").get<std::string>();
      g.titulo = e.at("titulo").get<std::string>();
      g.consola = consolaDeClave(e.at("consola").get<std::string>());
      g.archivo = e.at("archivo").get<std::string>();
      g.agregado = e.value("agregado", (int64_t)0);
      g.ultimaVez = e.value("ultimaVez", (int64_t)0);
      juegos_.push_back(std::move(g));
    }
  } catch (...) {
    juegos_.clear();
    std::error_code ec;
    fs::rename(archivo, datos_ / fs::u8path(u8"biblioteca.json.dañado"), ec);
  }
}

void Biblioteca::guardar() const {
  json j;
  j["version"] = 1;
  j["juegos"] = json::array();
  for (const auto& g : juegos_) {
    j["juegos"].push_back({{"id", g.id},
                           {"titulo", g.titulo},
                           {"consola", claveConsola(g.consola)},
                           {"archivo", g.archivo},
                           {"agregado", g.agregado},
                           {"ultimaVez", g.ultimaVez}});
  }
  fs::path tmp = datos_ / "biblioteca.json.tmp";
  {
    std::ofstream f(tmp, std::ios::trunc);
    f << j.dump(2);
    f.close();
    if (!f) return;
  }
  std::error_code ec;
  fs::rename(tmp, datos_ / "biblioteca.json", ec);
}

Biblioteca::ResultadoAgregar Biblioteca::agregar(const fs::path& archivo) {
  std::string error;
  auto rom = cargarRom(archivo, error);
  if (!rom) return {false, error};
  char id[9];
  std::snprintf(id, sizeof id, "%08x", rom->crc32);
  if (buscar(id)) return {false, "Ese juego ya está en tu biblioteca."};

  Juego g;
  g.id = id;
  g.titulo = rom->titulo;
  g.consola = rom->consola;
  g.archivo = std::string(id) + "." + rom->extension;
  g.agregado = ahora();
  {
    std::ofstream f(datos_ / "Juegos" / g.archivo, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(rom->datos.data()), (std::streamsize)rom->datos.size());
    f.close();
    if (!f) return {false, "No se pudo copiar el juego a la carpeta Datos."};
  }
  juegos_.push_back(g);
  guardar();
  return {true, "Agregado: " + g.titulo};
}

void Biblioteca::eliminar(const std::string& id) {
  auto it = std::find_if(juegos_.begin(), juegos_.end(), [&](const Juego& g) { return g.id == id; });
  if (it == juegos_.end()) return;
  std::error_code ec;
  fs::remove(rutaRom(*it), ec);
  juegos_.erase(it);
  guardar();
}

void Biblioteca::marcarJugado(const std::string& id) {
  for (auto& g : juegos_) {
    if (g.id == id) {
      // Asegura que una segunda llamada en el mismo segundo siga ordenando primero
      int64_t t = ahora();
      for (const auto& o : juegos_) t = std::max(t, o.ultimaVez + (o.id == id ? 0 : 1));
      g.ultimaVez = t;
      guardar();
      return;
    }
  }
}

std::vector<Juego> Biblioteca::listar(const std::string& filtro, Orden orden) const {
  std::string f = normalizar(filtro);
  std::vector<Juego> out;
  for (const auto& g : juegos_) {
    if (f.empty() || normalizar(g.titulo).find(f) != std::string::npos) out.push_back(g);
  }
  if (orden == Orden::Recientes) {
    std::stable_sort(out.begin(), out.end(), [](const Juego& a, const Juego& b) {
      if (a.ultimaVez != b.ultimaVez) return a.ultimaVez > b.ultimaVez;
      return a.agregado > b.agregado;
    });
  } else {
    std::stable_sort(out.begin(), out.end(), [](const Juego& a, const Juego& b) {
      return normalizar(a.titulo) < normalizar(b.titulo);
    });
  }
  return out;
}

const Juego* Biblioteca::buscar(const std::string& id) const {
  for (const auto& g : juegos_)
    if (g.id == id) return &g;
  return nullptr;
}

fs::path Biblioteca::rutaRom(const Juego& g) const { return datos_ / "Juegos" / g.archivo; }
fs::path Biblioteca::rutaPartida(const Juego& g) const { return datos_ / "Partidas" / (g.id + ".sav"); }
fs::path Biblioteca::rutaEstado(const Juego& g, int espacio) const {
  return datos_ / "Estados" / (g.id + ".ss" + std::to_string(espacio));
}

bool Biblioteca::sePuedeEscribir() const {
  fs::path prueba = datos_ / ".prueba-escritura";
  {
    std::ofstream f(prueba, std::ios::trunc);
    if (!f) return false;
    f << "ok";
    f.close();
    if (!f) return false;
  }
  std::error_code ec;
  fs::remove(prueba, ec);
  return true;
}
