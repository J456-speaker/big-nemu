#include "library/Biblioteca.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>

#include "core/Imagen.h"
#include "core/Texto.h"
#include "json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

int64_t ahora() {
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

const char* claveConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "gba";
    case Consola::GBC: return "gbc";
    case Consola::NES: return "nes";
    case Consola::SNES: return "snes";
    case Consola::N64: return "n64";
    default: return "gb";
  }
}

Consola consolaDeClave(const std::string& s) {
  if (s == "gba") return Consola::GBA;
  if (s == "gbc") return Consola::GBC;
  if (s == "nes") return Consola::NES;
  if (s == "snes") return Consola::SNES;
  if (s == "n64") return Consola::N64;
  return Consola::GB;
}

}  // namespace

Biblioteca::Biblioteca(fs::path datos) : datos_(std::move(datos)) {
  std::error_code ec;
  fs::create_directories(datos_ / "Juegos", ec);
  fs::create_directories(datos_ / "Partidas", ec);
  fs::create_directories(datos_ / "Estados", ec);
  fs::create_directories(datos_ / "Portadas", ec);
  cargar();
  for (const auto& e : fs::directory_iterator(datos_ / "Portadas", ec)) {
    std::string x = e.path().extension().u8string();
    if (x == ".png" || x == ".jpg") portadas_[e.path().stem().u8string()] = e.path();
  }
}

void Biblioteca::cargar() {
  juegos_.clear();
  carpetas_.clear();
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
      g.carpeta = e.value("carpeta", std::string());
      juegos_.push_back(std::move(g));
    }
    if (j.contains("carpetas"))
      for (const auto& c : j.at("carpetas")) carpetas_.push_back(c.get<std::string>());
  } catch (...) {
    juegos_.clear();
    carpetas_.clear();
    std::error_code ec;
    fs::rename(archivo, datos_ / fs::u8path(u8"biblioteca.json.dañado"), ec);
  }
}

void Biblioteca::guardar() const {
  json j;
  j["version"] = 1;
  j["juegos"] = json::array();
  for (const auto& g : juegos_) {
    json e = {{"id", g.id},          {"titulo", g.titulo},         {"consola", claveConsola(g.consola)},
              {"archivo", g.archivo}, {"agregado", g.agregado}, {"ultimaVez", g.ultimaVez}};
    if (!g.carpeta.empty()) e["carpeta"] = g.carpeta;
    j["juegos"].push_back(e);
  }
  j["carpetas"] = carpetas_;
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

std::vector<Juego> Biblioteca::listar(const std::string& filtro, Orden orden, std::optional<Consola> consola,
                                      std::optional<std::string> carpeta) const {
  std::string f = normalizarTexto(filtro);
  std::vector<Juego> out;
  for (const auto& g : juegos_) {
    if (consola && g.consola != *consola) continue;
    if (carpeta && g.carpeta != *carpeta) continue;
    if (f.empty() || normalizarTexto(g.titulo).find(f) != std::string::npos) out.push_back(g);
  }
  if (orden == Orden::Recientes) {
    std::stable_sort(out.begin(), out.end(), [](const Juego& a, const Juego& b) {
      if (a.ultimaVez != b.ultimaVez) return a.ultimaVez > b.ultimaVez;
      return a.agregado > b.agregado;
    });
  } else {
    std::stable_sort(out.begin(), out.end(), [](const Juego& a, const Juego& b) {
      return normalizarTexto(a.titulo) < normalizarTexto(b.titulo);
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

namespace {
const char* kExtPortada[] = {".png", ".jpg"};
}

Biblioteca::ResultadoAgregar Biblioteca::ponerPortada(const std::string& id, const fs::path& imagen) {
  const char* kMala = "Esa imagen no se puede usar. Elige un archivo PNG o JPG.";
  if (!buscar(id)) return {false, kMala};
  std::error_code ec;
  uintmax_t tam = fs::file_size(imagen, ec);
  if (ec || tam == 0 || tam > 30ull * 1024 * 1024) return {false, kMala};
  std::vector<uint8_t> bytes((size_t)tam);
  {
    std::ifstream f(imagen, std::ios::binary);
    f.read(reinterpret_cast<char*>(bytes.data()), (std::streamsize)tam);
    if (!f) return {false, kMala};
  }
  if (!esImagenValida(bytes.data(), bytes.size())) return {false, kMala};
  bool png = bytes.size() > 4 && bytes[0] == 0x89 && bytes[1] == 'P';
  quitarPortada(id);
  fs::path destino = datos_ / "Portadas" / (id + (png ? ".png" : ".jpg"));
  {
    std::ofstream f(destino, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(bytes.data()), (std::streamsize)bytes.size());
    f.close();
    if (!f) return {false, "No se pudo guardar la portada en la carpeta Datos."};
  }
  portadas_[id] = destino;
  return {true, "Portada guardada."};
}

void Biblioteca::quitarPortada(const std::string& id) {
  std::error_code ec;
  for (const char* e : kExtPortada) fs::remove(datos_ / "Portadas" / (id + e), ec);
  portadas_.erase(id);
}

fs::path Biblioteca::rutaPortada(const Juego& g) const {
  auto it = portadas_.find(g.id);
  return it == portadas_.end() ? fs::path() : it->second;
}

std::string Biblioteca::nombreValido(const std::string& nombre, const std::string& ignorar, std::string& error) const {
  size_t a = nombre.find_first_not_of(" \t"), b = nombre.find_last_not_of(" \t");
  std::string limpio = a == std::string::npos ? "" : nombre.substr(a, b - a + 1);
  if (limpio.empty()) {
    error = "Escribe un nombre para la carpeta.";
    return "";
  }
  for (const auto& c : carpetas_) {
    if (c != ignorar && normalizarTexto(c) == normalizarTexto(limpio)) {
      error = "Ya tienes una carpeta con ese nombre.";
      return "";
    }
  }
  return limpio;
}

Biblioteca::ResultadoAgregar Biblioteca::crearCarpeta(const std::string& nombre) {
  std::string error;
  std::string limpio = nombreValido(nombre, "", error);
  if (limpio.empty()) return {false, error};
  carpetas_.push_back(limpio);
  guardar();
  return {true, limpio};
}

Biblioteca::ResultadoAgregar Biblioteca::renombrarCarpeta(const std::string& vieja, const std::string& nueva) {
  auto it = std::find(carpetas_.begin(), carpetas_.end(), vieja);
  if (it == carpetas_.end()) return {false, "Esa carpeta ya no existe."};
  std::string error;
  std::string limpio = nombreValido(nueva, vieja, error);
  if (limpio.empty()) return {false, error};
  *it = limpio;
  for (auto& g : juegos_)
    if (g.carpeta == vieja) g.carpeta = limpio;
  guardar();
  return {true, limpio};
}

bool Biblioteca::borrarCarpeta(const std::string& nombre) {
  auto it = std::find(carpetas_.begin(), carpetas_.end(), nombre);
  if (it == carpetas_.end()) return false;
  carpetas_.erase(it);
  for (auto& g : juegos_)
    if (g.carpeta == nombre) g.carpeta.clear();
  guardar();
  return true;
}

bool Biblioteca::moverACarpeta(const std::string& id, const std::string& carpeta) {
  if (!carpeta.empty() && std::find(carpetas_.begin(), carpetas_.end(), carpeta) == carpetas_.end()) return false;
  for (auto& g : juegos_) {
    if (g.id == id) {
      g.carpeta = carpeta;
      guardar();
      return true;
    }
  }
  return false;
}
