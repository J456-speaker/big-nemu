#include "audio/Musica.h"

#include <algorithm>
#include <fstream>

#include "core/Texto.h"

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"

namespace fs = std::filesystem;

namespace {
constexpr uintmax_t kMaxMp3 = 200ull * 1024 * 1024;

bool leerBytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::error_code ec;
  uintmax_t tam = fs::file_size(p, ec);
  if (ec || tam == 0 || tam > kMaxMp3) return false;
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.resize((size_t)tam);
  f.read(reinterpret_cast<char*>(out.data()), (std::streamsize)tam);
  return (bool)f;
}

bool esMp3(const fs::path& p) {
  std::string e = p.extension().u8string();
  std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return e == ".mp3";
}
}  // namespace

// ---------------------------------------------------------------- CancionMp3

struct CancionMp3::Decodificador {
  drmp3 mp3{};
};

std::unique_ptr<CancionMp3> CancionMp3::abrir(const fs::path& ruta) {
  std::unique_ptr<CancionMp3> c(new CancionMp3());
  if (!leerBytes(ruta, c->bytes_)) return nullptr;
  c->dec_ = std::make_unique<Decodificador>();
  if (!drmp3_init_memory(&c->dec_->mp3, c->bytes_.data(), c->bytes_.size(), nullptr)) {
    c->dec_.reset();
    return nullptr;
  }
  // Un archivo que no es mp3 puede "abrir" pero no da ni un cuadro: se rechaza.
  float prueba[2 * 64];
  if (drmp3_read_pcm_frames_f32(&c->dec_->mp3, 64, prueba) == 0) return nullptr;
  drmp3_seek_to_pcm_frame(&c->dec_->mp3, 0);
  return c;
}

CancionMp3::~CancionMp3() {
  if (dec_) drmp3_uninit(&dec_->mp3);
}

int CancionMp3::frecuencia() const { return (int)dec_->mp3.sampleRate; }
int CancionMp3::canales() const { return (int)dec_->mp3.channels; }

size_t CancionMp3::leer(float* destino, size_t maxCuadros) {
  return (size_t)drmp3_read_pcm_frames_f32(&dec_->mp3, maxCuadros, destino);
}

// ---------------------------------------------------------------- ListaMusica

ListaMusica::ListaMusica(fs::path datos) : carpeta_(std::move(datos) / "Musica") {
  std::error_code ec;
  fs::create_directories(carpeta_, ec);
}

ListaMusica::Resultado ListaMusica::agregar(const fs::path& mp3) {
  const char* kNoMp3 = "Ese archivo no es un .mp3 que se pueda reproducir.";
  if (!esMp3(mp3) || !CancionMp3::abrir(mp3)) return {false, kNoMp3};
  std::string nombre = mp3.stem().u8string();
  std::error_code ec;
  fs::copy_file(mp3, ruta(nombre), fs::copy_options::overwrite_existing, ec);
  if (ec) return {false, "No se pudo copiar la canción a la carpeta Datos."};
  return {true, u8"Canción agregada: " + nombre};
}

void ListaMusica::quitar(const std::string& nombre) {
  std::error_code ec;
  fs::remove(ruta(nombre), ec);
}

std::vector<std::string> ListaMusica::canciones() const {
  std::vector<std::string> out;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(carpeta_, ec))
    if (e.is_regular_file(ec) && esMp3(e.path())) out.push_back(e.path().stem().u8string());
  std::sort(out.begin(), out.end(),
            [](const std::string& a, const std::string& b) { return normalizarTexto(a) < normalizarTexto(b); });
  return out;
}

fs::path ListaMusica::ruta(const std::string& nombre) const { return carpeta_ / fs::u8path(nombre + ".mp3"); }

std::string ListaMusica::siguiente(const std::string& nombre) const {
  auto c = canciones();
  if (c.empty()) return "";
  for (size_t i = 0; i < c.size(); ++i)
    if (c[i] == nombre) return c[(i + 1) % c.size()];
  return c[0];
}

std::string cancionAlTerminar(const ListaMusica& lista, const std::string& actual, bool repetir) {
  auto c = lista.canciones();
  if (repetir && std::find(c.begin(), c.end(), actual) != c.end()) return actual;
  return lista.siguiente(actual);
}
