#include "emu/Nucleo.h"

#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_stdinc.h>

#include <cstdio>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <fstream>
#include <map>

#include "libretro.h"

namespace fs = std::filesystem;

namespace {
bool leerArchivo(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), {});
  return true;
}

// Escribe con archivo temporal y renombrado, para no dejar una partida a medias.
bool escribirSeguro(const fs::path& p, const uint8_t* d, size_t n) {
  fs::path tmp = p;
  tmp += ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(d), (std::streamsize)n);
    if (!f) return false;
  }
  std::error_code ec;
  fs::rename(tmp, p, ec);
  if (ec) {  // en Windows rename no reemplaza si el destino existe
    fs::remove(p, ec);
    fs::rename(tmp, p, ec);
  }
  return !ec;
}

// Opciones de los núcleos que Big Nemu fija; las demás quedan con el valor del núcleo.
const std::map<std::string, std::string> kOpciones = {
    {"mgba_use_bios", "OFF"},
    {"mgba_skip_bios", "ON"},
    {"mgba_sgb_borders", "OFF"},
};

template <typename F>
F funcion(SDL_SharedObject* so, const char* nombre) {
  return reinterpret_cast<F>(SDL_LoadFunction(so, nombre));
}
}  // namespace

struct NucleoInterno {
  SDL_SharedObject* so = nullptr;
  void (*init)() = nullptr;
  void (*deinit)() = nullptr;
  void (*get_system_info)(retro_system_info*) = nullptr;
  void (*get_system_av_info)(retro_system_av_info*) = nullptr;
  void (*set_environment)(retro_environment_t) = nullptr;
  void (*set_video_refresh)(retro_video_refresh_t) = nullptr;
  void (*set_audio_sample)(retro_audio_sample_t) = nullptr;
  void (*set_audio_sample_batch)(retro_audio_sample_batch_t) = nullptr;
  void (*set_input_poll)(retro_input_poll_t) = nullptr;
  void (*set_input_state)(retro_input_state_t) = nullptr;
  void (*set_controller_port_device)(unsigned, unsigned) = nullptr;
  bool (*load_game)(const retro_game_info*) = nullptr;
  void (*unload_game)() = nullptr;
  void (*run)() = nullptr;
  void (*reset)() = nullptr;
  size_t (*serialize_size)() = nullptr;
  bool (*serialize)(void*, size_t) = nullptr;
  bool (*unserialize)(const void*, size_t) = nullptr;
  void* (*get_memory_data)(unsigned) = nullptr;
  size_t (*get_memory_size)(unsigned) = nullptr;

  bool iniciado = false, juegoCargado = false;
  retro_pixel_format formato = RETRO_PIXEL_FORMAT_0RGB1555;
  retro_system_av_info av{};
  InfoNucleo info;
  std::string carpeta;  // carpeta de sistema y de partidas que se le da al núcleo
  std::vector<uint8_t> rom;
  std::string rutaJuego;
  bool necesitaArchivo = false;  // el núcleo lee el juego desde un archivo (need_fullpath)
  fs::path archivoTemporal;
  fs::path rutaSav;
  std::vector<uint8_t> ultimaPartida;  // lo último que se escribió o leyó del .sav
  std::vector<uint32_t> imagen;
  int ancho = 0, alto = 0;
  std::vector<int16_t> audio;
  size_t audioLeido = 0;  // muestras ya entregadas del principio de "audio"
  uint32_t botones = 0;

  bool cargar(const fs::path& libreria, std::string& error) {
    so = SDL_LoadObject(libreria.u8string().c_str());
    if (!so) {
      error = "No se encontró el núcleo " + libreria.filename().u8string() + ".";
      return false;
    }
#define CARGAR(x) x = funcion<decltype(x)>(so, "retro_" #x)
    CARGAR(init); CARGAR(deinit); CARGAR(get_system_info); CARGAR(get_system_av_info);
    CARGAR(set_environment); CARGAR(set_video_refresh); CARGAR(set_audio_sample);
    CARGAR(set_audio_sample_batch); CARGAR(set_input_poll); CARGAR(set_input_state);
    CARGAR(set_controller_port_device); CARGAR(load_game); CARGAR(unload_game); CARGAR(run);
    CARGAR(reset); CARGAR(serialize_size); CARGAR(serialize); CARGAR(unserialize);
    CARGAR(get_memory_data); CARGAR(get_memory_size);
#undef CARGAR
    if (!init || !deinit || !get_system_info || !get_system_av_info || !set_environment || !set_video_refresh ||
        !set_audio_sample || !set_audio_sample_batch || !set_input_poll || !set_input_state || !load_game ||
        !unload_game || !run || !reset || !serialize_size || !serialize || !unserialize || !get_memory_data ||
        !get_memory_size) {
      error = "No se encontró el núcleo " + libreria.filename().u8string() + ".";  // falta o está dañado
      return false;
    }
    retro_system_info si{};
    get_system_info(&si);
    info.nombre = si.library_name ? si.library_name : "";
    info.version = si.library_version ? si.library_version : "";
    necesitaArchivo = si.need_fullpath;
    return true;
  }

  void cerrar() {
    if (juegoCargado) unload_game();
    if (iniciado) deinit();
    if (so) SDL_UnloadObject(so);
    std::error_code ec;
    if (!archivoTemporal.empty()) fs::remove(archivoTemporal, ec);
    juegoCargado = iniciado = false;
    so = nullptr;
  }

  uint8_t* memoriaPartida(size_t& tam) {
    tam = get_memory_size(RETRO_MEMORY_SAVE_RAM);
    return tam ? static_cast<uint8_t*>(get_memory_data(RETRO_MEMORY_SAVE_RAM)) : nullptr;
  }
};

namespace {
NucleoInterno* activo = nullptr;  // libretro usa funciones sueltas: el núcleo abierto ahora

// Mensajes del núcleo: solo se muestran si la variable de entorno BIGNEMU_LOG existe.
void RETRO_CALLCONV registro(enum retro_log_level, const char* fmt, ...) {
  static const bool mostrar = SDL_getenv_unsafe("BIGNEMU_LOG") != nullptr;
  if (!mostrar) return;
  va_list ap;
  va_start(ap, fmt);
  std::vfprintf(stderr, fmt, ap);
  va_end(ap);
}

bool RETRO_CALLCONV entorno(unsigned cmd, void* data) {
  NucleoInterno* n = activo;
  switch (cmd) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
      *static_cast<bool*>(data) = true;
      return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
      auto f = *static_cast<const retro_pixel_format*>(data);
      if (f != RETRO_PIXEL_FORMAT_0RGB1555 && f != RETRO_PIXEL_FORMAT_XRGB8888 && f != RETRO_PIXEL_FORMAT_RGB565)
        return false;
      if (n) n->formato = f;
      return true;
    }
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
      if (!n) return false;
      *static_cast<const char**>(data) = n->carpeta.c_str();
      return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
      auto* v = static_cast<retro_variable*>(data);
      auto it = v && v->key ? kOpciones.find(v->key) : kOpciones.end();
      if (it == kOpciones.end()) return false;
      v->value = it->second.c_str();
      return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
      *static_cast<bool*>(data) = false;
      return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      static_cast<retro_log_callback*>(data)->log = registro;
      return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
      return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:
    case RETRO_ENVIRONMENT_SET_SUBSYSTEM_INFO:
      return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
      if (n) n->av.geometry = *static_cast<const retro_game_geometry*>(data);
      return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
      if (n) n->av = *static_cast<const retro_system_av_info*>(data);
      return true;
    default:
      return false;
  }
}

inline uint32_t xbgr(uint8_t r, uint8_t g, uint8_t b) { return 0xFF000000u | (b << 16) | (g << 8) | r; }

void RETRO_CALLCONV video(const void* datos, unsigned w, unsigned h, size_t pitch) {
  NucleoInterno* n = activo;
  if (!n || !datos || !w || !h) return;  // sin datos: repetir el cuadro anterior
  n->ancho = (int)w;
  n->alto = (int)h;
  n->imagen.resize((size_t)w * h);
  const uint8_t* fila = static_cast<const uint8_t*>(datos);
  for (unsigned y = 0; y < h; ++y, fila += pitch) {
    uint32_t* out = &n->imagen[(size_t)y * w];
    if (n->formato == RETRO_PIXEL_FORMAT_XRGB8888) {
      const uint32_t* p = reinterpret_cast<const uint32_t*>(fila);
      for (unsigned x = 0; x < w; ++x) out[x] = xbgr((p[x] >> 16) & 0xFF, (p[x] >> 8) & 0xFF, p[x] & 0xFF);
    } else if (n->formato == RETRO_PIXEL_FORMAT_RGB565) {
      const uint16_t* p = reinterpret_cast<const uint16_t*>(fila);
      for (unsigned x = 0; x < w; ++x) {
        uint8_t r = (p[x] >> 11) & 31, g = (p[x] >> 5) & 63, b = p[x] & 31;
        out[x] = xbgr((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));
      }
    } else {
      const uint16_t* p = reinterpret_cast<const uint16_t*>(fila);
      for (unsigned x = 0; x < w; ++x) {
        uint8_t r = (p[x] >> 10) & 31, g = (p[x] >> 5) & 31, b = p[x] & 31;
        out[x] = xbgr((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2));
      }
    }
  }
}

void RETRO_CALLCONV muestra(int16_t izq, int16_t der) {
  if (!activo) return;
  activo->audio.push_back(izq);
  activo->audio.push_back(der);
}

size_t RETRO_CALLCONV lote(const int16_t* datos, size_t cuadros) {
  if (activo) activo->audio.insert(activo->audio.end(), datos, datos + cuadros * 2);
  return cuadros;
}

void RETRO_CALLCONV sondeo() {}

int16_t RETRO_CALLCONV estadoBoton(unsigned puerto, unsigned dispositivo, unsigned, unsigned id) {
  if (!activo || puerto != 0 || dispositivo != RETRO_DEVICE_JOYPAD) return 0;
  if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return (int16_t)(activo->botones & 0xFFFF);
  return id < 16 ? (int16_t)((activo->botones >> id) & 1) : 0;
}
}  // namespace

std::optional<InfoNucleo> leerInfoNucleo(const fs::path& libreria) {
  SDL_SharedObject* so = SDL_LoadObject(libreria.u8string().c_str());
  if (!so) return std::nullopt;
  auto gsi = funcion<void (*)(retro_system_info*)>(so, "retro_get_system_info");
  std::optional<InfoNucleo> r;
  if (gsi) {
    retro_system_info si{};
    gsi(&si);
    r = InfoNucleo{si.library_name ? si.library_name : "", si.library_version ? si.library_version : ""};
  }
  SDL_UnloadObject(so);
  return r;
}

Nucleo::Nucleo() : d_(std::make_unique<NucleoInterno>()) {}

std::unique_ptr<Nucleo> Nucleo::abrir(const fs::path& libreria, const RomCargada& rom, const fs::path& rutaSav,
                                      std::string& error) {
  if (activo) {
    error = "Ya hay un juego abierto.";
    return nullptr;
  }
  std::error_code ec;
  if (!fs::is_directory(rutaSav.parent_path(), ec)) {
    error = "No se pudo crear el archivo de partida en la carpeta Datos.";
    return nullptr;
  }
  std::unique_ptr<Nucleo> e(new Nucleo());
  NucleoInterno& n = *e->d_;
  if (!n.cargar(libreria, error)) {
    n.cerrar();
    return nullptr;
  }
  activo = &n;
  n.carpeta = rutaSav.parent_path().u8string();
  n.rutaSav = rutaSav;
  n.rom = rom.datos;
  n.rutaJuego = "juego." + rom.extension;
  if (n.necesitaArchivo) {
    // Algunos núcleos (FCEUmm) abren el juego desde un archivo: se escribe una copia temporal,
    // así también funcionan los juegos que vienen dentro de un .zip.
    fs::path dir = fs::temp_directory_path(ec) / "BigNemu";
    fs::create_directories(dir, ec);
    n.archivoTemporal = dir / n.rutaJuego;
    if (!escribirSeguro(n.archivoTemporal, n.rom.data(), n.rom.size())) {
      error = "No se pudo preparar el juego en la carpeta temporal.";
      n.cerrar();
      activo = nullptr;
      return nullptr;
    }
    n.rutaJuego = n.archivoTemporal.u8string();
  }
  n.set_environment(entorno);
  n.set_video_refresh(video);
  n.set_audio_sample(muestra);
  n.set_audio_sample_batch(lote);
  n.set_input_poll(sondeo);
  n.set_input_state(estadoBoton);
  n.init();
  n.iniciado = true;

  retro_game_info juego{};
  juego.path = n.rutaJuego.c_str();
  juego.data = n.rom.data();
  juego.size = n.rom.size();
  if (!n.load_game(&juego)) {
    error = "El núcleo no pudo abrir este juego.";
    n.cerrar();
    activo = nullptr;
    return nullptr;
  }
  n.juegoCargado = true;
  if (n.set_controller_port_device) n.set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
  n.get_system_av_info(&n.av);
  n.ancho = (int)n.av.geometry.base_width;
  n.alto = (int)n.av.geometry.base_height;
  n.imagen.assign((size_t)std::max(1, n.ancho) * std::max(1, n.alto), 0xFF000000u);

  // Partida guardada: se copia a la memoria del juego.
  size_t tam = 0;
  uint8_t* mem = n.memoriaPartida(tam);
  std::vector<uint8_t> guardada;
  if (mem && leerArchivo(rutaSav, guardada)) {
    std::memcpy(mem, guardada.data(), std::min(tam, guardada.size()));
    n.ultimaPartida.assign(mem, mem + tam);
  }
  return e;
}

Nucleo::~Nucleo() {
  guardarPartida();
  d_->cerrar();
  if (activo == d_.get()) activo = nullptr;
}

void Nucleo::ejecutarCuadro(uint32_t botones) {
  d_->botones = botones;
  d_->run();
}

const uint32_t* Nucleo::imagen() const { return d_->imagen.data(); }
int Nucleo::ancho() const { return d_->ancho; }
int Nucleo::alto() const { return d_->alto; }
int Nucleo::frecuenciaAudio() const { return (int)std::lround(d_->av.timing.sample_rate); }
double Nucleo::cuadrosPorSegundo() const { return d_->av.timing.fps; }
InfoNucleo Nucleo::info() const { return d_->info; }

size_t Nucleo::leerAudio(int16_t* destino, size_t maxCuadros) {
  NucleoInterno& n = *d_;
  size_t disponibles = (n.audio.size() - n.audioLeido) / 2;
  size_t c = std::min(disponibles, maxCuadros);
  std::memcpy(destino, n.audio.data() + n.audioLeido, c * 2 * sizeof(int16_t));
  n.audioLeido += c * 2;
  if (n.audioLeido == n.audio.size()) {
    n.audio.clear();
    n.audioLeido = 0;
  }
  return c;
}

bool Nucleo::guardarEstado(const fs::path& ruta) {
  size_t tam = d_->serialize_size();
  if (!tam) return false;
  std::vector<uint8_t> b(tam);
  if (!d_->serialize(b.data(), tam)) return false;
  return escribirSeguro(ruta, b.data(), b.size());
}

bool Nucleo::cargarEstado(const fs::path& ruta) {
  std::vector<uint8_t> b;
  if (!leerArchivo(ruta, b) || b.empty()) return false;
  if (b.size() < d_->serialize_size()) return false;  // de otra versión o dañado
  return d_->unserialize(b.data(), b.size());
}

void Nucleo::reiniciar() { d_->reset(); }

void Nucleo::guardarPartida() {
  NucleoInterno& n = *d_;
  if (!n.juegoCargado) return;
  size_t tam = 0;
  uint8_t* mem = n.memoriaPartida(tam);
  if (!mem) return;
  if (n.ultimaPartida.size() == tam && std::memcmp(n.ultimaPartida.data(), mem, tam) == 0) return;
  if (escribirSeguro(n.rutaSav, mem, tam)) n.ultimaPartida.assign(mem, mem + tam);
}
