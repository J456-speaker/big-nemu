#include "emu/Nucleo.h"

#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_video.h>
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
#ifdef __APPLE__
    // En Mac, el OpenGL de Apple (sobre Metal) deja la imagen de GLideN64 en negro. Angrylion dibuja
    // el N64 por software, sin OpenGL, y funciona; necesita el RSP de bajo nivel (cxd4).
    {"mupen64plus-rdp-plugin", "angrylion"},
    {"mupen64plus-rsp-plugin", "cxd4"},
#endif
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
  static constexpr unsigned kPuertos = 4;
  uint32_t botones[kPuertos] = {};
  int16_t ejes[kPuertos][2][2] = {};
  unsigned consultas[kPuertos] = {};
  // Opciones que el núcleo declara, con su valor predeterminado (las de kOpciones mandan).
  std::map<std::string, std::string> opciones;

  void registrarDefinicionesV1(const retro_core_option_definition* d) {
    for (; d && d->key; ++d)
      if (d->default_value) opciones[d->key] = d->default_value;
      else if (d->values[0].value) opciones[d->key] = d->values[0].value;
  }
  void registrarDefinicionesV2(const retro_core_option_v2_definition* d) {
    for (; d && d->key; ++d)
      if (d->default_value) opciones[d->key] = d->default_value;
      else if (d->values[0].value) opciones[d->key] = d->values[0].value;
  }

  // ---- Dibujo con OpenGL (N64): ventana oculta con su propio contexto y un framebuffer ----
  bool usaGL = false;
  retro_hw_render_callback hw{};
  SDL_Window* ventanaGL = nullptr;
  SDL_GLContext contextoGL = nullptr;
  bool videoIniciado = false;
  GLuint fbo = 0, colorRb = 0, profRb = 0;
  int fboAncho = 0, fboAlto = 0;
  std::vector<uint32_t> lectura;
  struct {
    PFNGLGENFRAMEBUFFERSPROC GenFramebuffers;
    PFNGLBINDFRAMEBUFFERPROC BindFramebuffer;
    PFNGLDELETEFRAMEBUFFERSPROC DeleteFramebuffers;
    PFNGLGENRENDERBUFFERSPROC GenRenderbuffers;
    PFNGLBINDRENDERBUFFERPROC BindRenderbuffer;
    PFNGLDELETERENDERBUFFERSPROC DeleteRenderbuffers;
    PFNGLRENDERBUFFERSTORAGEPROC RenderbufferStorage;
    PFNGLFRAMEBUFFERRENDERBUFFERPROC FramebufferRenderbuffer;
    PFNGLCHECKFRAMEBUFFERSTATUSPROC CheckFramebufferStatus;
    void(APIENTRY* ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
    void(APIENTRY* PixelStorei)(GLenum, GLint);
    const GLubyte*(APIENTRY* GetString)(GLenum);
    GLenum(APIENTRY* GetError)();
  } gl{};
  int lecturasGL = 0;  // para el diagnóstico con BIGNEMU_LOG

  // El contexto de Big Nemu se pone activo mientras corre el núcleo y después se devuelve el anterior.
  struct ContextoActivo {
    SDL_Window* w = nullptr;
    SDL_GLContext c = nullptr;
    bool cambiado = false;
    ContextoActivo(NucleoInterno& n) {
      if (!n.contextoGL) return;
      w = SDL_GL_GetCurrentWindow();
      c = SDL_GL_GetCurrentContext();
      if (c != n.contextoGL) cambiado = SDL_GL_MakeCurrent(n.ventanaGL, n.contextoGL);
    }
    ~ContextoActivo() {
      if (cambiado) SDL_GL_MakeCurrent(w, c);
    }
  };

  bool crearGL(std::string& error) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
      error = "No se pudo iniciar el video para este juego.";
      return false;
    }
    videoIniciado = true;
    SDL_GL_ResetAttributes();
    bool core = hw.context_type == RETRO_HW_CONTEXT_OPENGL_CORE;
    if (core) {
      SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, std::max(3u, hw.version_major));
      SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, hw.version_major ? hw.version_minor : 3);
      SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
      SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    }
    SDL_GLContext antes = SDL_GL_GetCurrentContext();
    SDL_Window* antesW = SDL_GL_GetCurrentWindow();
    ventanaGL = SDL_CreateWindow("Big Nemu GL", 64, 64,
                                 SDL_WINDOW_OPENGL | (SDL_getenv_unsafe("BIGNEMU_GL_VISIBLE") ? 0 : SDL_WINDOW_HIDDEN));
    if (ventanaGL) contextoGL = SDL_GL_CreateContext(ventanaGL);
    SDL_GL_ResetAttributes();
    if (!contextoGL) {
      error = "Tu computadora no tiene OpenGL 3.3, que hace falta para los juegos de N64.";
      if (antes) SDL_GL_MakeCurrent(antesW, antes);
      return false;
    }
#define GLF(x) gl.x = reinterpret_cast<decltype(gl.x)>(SDL_GL_GetProcAddress("gl" #x))
    GLF(GenFramebuffers); GLF(BindFramebuffer); GLF(DeleteFramebuffers); GLF(GenRenderbuffers);
    GLF(BindRenderbuffer); GLF(DeleteRenderbuffers); GLF(RenderbufferStorage); GLF(FramebufferRenderbuffer);
    GLF(CheckFramebufferStatus); GLF(ReadPixels); GLF(PixelStorei); GLF(GetString); GLF(GetError);
#undef GLF
    bool ok = gl.GenFramebuffers && gl.BindFramebuffer && gl.GenRenderbuffers && gl.RenderbufferStorage &&
              gl.FramebufferRenderbuffer && gl.ReadPixels;
    if (ok) {
      fboAncho = std::max(1u, av.geometry.max_width);
      fboAlto = std::max(1u, av.geometry.max_height);
      gl.GenFramebuffers(1, &fbo);
      gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
      gl.GenRenderbuffers(1, &colorRb);
      gl.BindRenderbuffer(GL_RENDERBUFFER, colorRb);
      gl.RenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, fboAncho, fboAlto);
      gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRb);
      if (hw.depth) {
        gl.GenRenderbuffers(1, &profRb);
        gl.BindRenderbuffer(GL_RENDERBUFFER, profRb);
        gl.RenderbufferStorage(GL_RENDERBUFFER, hw.stencil ? GL_DEPTH24_STENCIL8 : GL_DEPTH_COMPONENT24, fboAncho,
                               fboAlto);
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, hw.stencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT,
                                   GL_RENDERBUFFER, profRb);
      }
      ok = gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }
    if (!ok) error = "Tu computadora no tiene OpenGL 3.3, que hace falta para los juegos de N64.";
    else if (hw.context_reset) hw.context_reset();  // aquí el núcleo prepara sus gráficos
    if (antes) SDL_GL_MakeCurrent(antesW, antes);
    return ok;
  }

  void cerrarGL() {
    if (contextoGL) {
      ContextoActivo activoGL(*this);
      if (fbo) gl.DeleteFramebuffers(1, &fbo);
      if (colorRb) gl.DeleteRenderbuffers(1, &colorRb);
      if (profRb) gl.DeleteRenderbuffers(1, &profRb);
    }
    if (contextoGL) SDL_GL_DestroyContext(contextoGL);
    if (ventanaGL) SDL_DestroyWindow(ventanaGL);
    contextoGL = nullptr;
    ventanaGL = nullptr;
    fbo = colorRb = profRb = 0;
    if (videoIniciado) SDL_QuitSubSystem(SDL_INIT_VIDEO);
    videoIniciado = false;
  }

  // Lee el cuadro que el núcleo dibujó en el framebuffer (de abajo hacia arriba en OpenGL).
  void leerCuadroGL(unsigned w, unsigned h) {
    w = std::min<unsigned>(w, fboAncho);
    h = std::min<unsigned>(h, fboAlto);
    lectura.resize((size_t)w * h);
    gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, lectura.data());
    ancho = (int)w;
    alto = (int)h;
    imagen.resize((size_t)w * h);
    for (unsigned y = 0; y < h; ++y) {
      unsigned origen = hw.bottom_left_origin ? h - 1 - y : y;
      uint32_t* out = &imagen[(size_t)y * w];
      const uint32_t* in = &lectura[(size_t)origen * w];
      for (unsigned x = 0; x < w; ++x) out[x] = in[x] | 0xFF000000u;  // RGBA en memoria = XBGR8888
    }
    // Diagnóstico (solo con BIGNEMU_LOG): qué OpenGL hay y qué se leyó del framebuffer
    static const bool diag = SDL_getenv_unsafe("BIGNEMU_LOG") != nullptr;
    if (diag && (lecturasGL++ % 60) == 0) {
      if (lecturasGL == 1 && gl.GetString)
        std::fprintf(stderr, "bignemu-gl: version=%s renderer=%s\n", (const char*)gl.GetString(GL_VERSION),
                     (const char*)gl.GetString(GL_RENDERER));
      unsigned colores = 0;
      uint32_t previo = 0;
      for (size_t i = 0; i < imagen.size() && colores < 50; i += 97)
        if (i == 0 || imagen[i] != previo) { previo = imagen[i]; ++colores; }
      std::fprintf(stderr, "bignemu-gl: lectura %d %ux%u fbo=%ux%u estado=%x error=%x centro=%08x cambios=%u\n",
                   lecturasGL, w, h, fboAncho, fboAlto,
                   gl.CheckFramebufferStatus ? gl.CheckFramebufferStatus(GL_FRAMEBUFFER) : 0,
                   gl.GetError ? gl.GetError() : 0, imagen[(size_t)(h / 2) * w + w / 2], colores);
    }
  }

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
    {
      ContextoActivo activoGL(*this);  // el núcleo de N64 limpia sus gráficos con su contexto activo
      if (juegoCargado) unload_game();
      if (contextoGL && hw.context_destroy) hw.context_destroy();
      if (iniciado) deinit();
    }
    if (usaGL) cerrarGL();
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
      if (!v || !v->key) return false;
      // Para diagnóstico: BIGNEMU_OPC="clave=valor;clave=valor" cambia opciones del núcleo
      static const std::map<std::string, std::string> extra = [] {
        std::map<std::string, std::string> m;
        const char* e = SDL_getenv_unsafe("BIGNEMU_OPC");
        std::string t = e ? e : "";
        size_t i = 0;
        while (i < t.size()) {
          size_t f = t.find(';', i);
          if (f == std::string::npos) f = t.size();
          std::string par = t.substr(i, f - i);
          size_t igual = par.find('=');
          if (igual != std::string::npos) m[par.substr(0, igual)] = par.substr(igual + 1);
          i = f + 1;
        }
        return m;
      }();
      auto xt = extra.find(v->key);
      if (xt != extra.end()) {
        v->value = xt->second.c_str();
        return true;
      }
      auto it = kOpciones.find(v->key);
      if (it != kOpciones.end()) {
        v->value = it->second.c_str();
        return true;
      }
      if (!n) return false;
      auto jt = n->opciones.find(v->key);
      if (jt == n->opciones.end()) return false;
      v->value = jt->second.c_str();
      return true;
    }
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
      *static_cast<unsigned*>(data) = 2;
      return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:  // "Descripción; valor1|valor2": el primero es el predeterminado
      for (auto* v = static_cast<const retro_variable*>(data); n && v && v->key; ++v) {
        std::string s = v->value ? v->value : "";
        size_t a = s.find("; ");
        if (a == std::string::npos) continue;
        s = s.substr(a + 2);
        n->opciones[v->key] = s.substr(0, s.find('|'));
      }
      return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS:
      if (n) n->registrarDefinicionesV1(static_cast<const retro_core_option_definition*>(data));
      return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL:
      if (n) n->registrarDefinicionesV1(static_cast<const retro_core_options_intl*>(data)->us);
      return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
      if (n && data) n->registrarDefinicionesV2(static_cast<const retro_core_options_v2*>(data)->definitions);
      return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL:
      if (n && data && static_cast<const retro_core_options_v2_intl*>(data)->us)
        n->registrarDefinicionesV2(static_cast<const retro_core_options_v2_intl*>(data)->us->definitions);
      return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_DISPLAY:
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_UPDATE_DISPLAY_CALLBACK:
      return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
      *static_cast<bool*>(data) = false;
      return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      static_cast<retro_log_callback*>(data)->log = registro;
      return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
      return true;
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:
    case RETRO_ENVIRONMENT_SET_SUBSYSTEM_INFO:
      return true;
    case RETRO_ENVIRONMENT_SET_HW_RENDER: {
      auto* h = static_cast<retro_hw_render_callback*>(data);
      if (!n || (h->context_type != RETRO_HW_CONTEXT_OPENGL && h->context_type != RETRO_HW_CONTEXT_OPENGL_CORE))
        return false;
      h->get_current_framebuffer = []() -> uintptr_t { return activo ? activo->fbo : 0; };
      h->get_proc_address = [](const char* s) -> retro_proc_address_t {
        return reinterpret_cast<retro_proc_address_t>(SDL_GL_GetProcAddress(s));
      };
      n->hw = *h;
      n->usaGL = true;
      return true;
    }
    case RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER:
      *static_cast<unsigned*>(data) = RETRO_HW_CONTEXT_OPENGL_CORE;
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
  if (n && datos == RETRO_HW_FRAME_BUFFER_VALID) {
    if (n->contextoGL && w && h) n->leerCuadroGL(w, h);
    return;
  }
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

int16_t RETRO_CALLCONV estadoBoton(unsigned puerto, unsigned dispositivo, unsigned indice, unsigned id) {
  if (!activo || puerto >= NucleoInterno::kPuertos) return 0;
  ++activo->consultas[puerto];
  if (dispositivo == RETRO_DEVICE_ANALOG)
    return indice <= 1 && id <= 1 ? activo->ejes[puerto][indice][id] : 0;
  if (dispositivo != RETRO_DEVICE_JOYPAD) return 0;
  const uint32_t b = activo->botones[puerto];
  if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return (int16_t)(b & 0xFFFF);
  return id < 16 ? (int16_t)((b >> id) & 1) : 0;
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
  if (n.set_controller_port_device)  // los 4 puertos con control, para el multijugador local
    for (unsigned p = 0; p < NucleoInterno::kPuertos; ++p) n.set_controller_port_device(p, RETRO_DEVICE_JOYPAD);
  n.get_system_av_info(&n.av);
  if (n.usaGL && !n.crearGL(error)) {
    n.cerrar();
    activo = nullptr;
    return nullptr;
  }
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
  d_->botones[0] = botones;
  NucleoInterno::ContextoActivo gl(*d_);
  d_->run();
}

void Nucleo::fijarEjes(int16_t izqX, int16_t izqY, int16_t derX, int16_t derY) { fijarEjes(0, izqX, izqY, derX, derY); }

void Nucleo::fijarEjes(unsigned p, int16_t izqX, int16_t izqY, int16_t derX, int16_t derY) {
  if (p >= NucleoInterno::kPuertos) return;
  d_->ejes[p][0][0] = izqX;
  d_->ejes[p][0][1] = izqY;
  d_->ejes[p][1][0] = derX;
  d_->ejes[p][1][1] = derY;
}

void Nucleo::fijarBotonesJugador(unsigned p, uint32_t b) {
  if (p >= 1 && p < NucleoInterno::kPuertos) d_->botones[p] = b;
}

uint32_t Nucleo::botonesJugador(unsigned p) const { return p < NucleoInterno::kPuertos ? d_->botones[p] : 0; }

unsigned Nucleo::consultasJugador(unsigned p) const { return p < NucleoInterno::kPuertos ? d_->consultas[p] : 0; }

int16_t Nucleo::eje(int stick, int e, unsigned p) const {
  return (p < NucleoInterno::kPuertos && stick >= 0 && stick < 2 && e >= 0 && e < 2) ? d_->ejes[p][stick][e] : 0;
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
  NucleoInterno::ContextoActivo gl(*d_);
  size_t tam = d_->serialize_size();
  if (!tam) return false;
  std::vector<uint8_t> b(tam);
  if (!d_->serialize(b.data(), tam)) return false;
  return escribirSeguro(ruta, b.data(), b.size());
}

bool Nucleo::cargarEstado(const fs::path& ruta) {
  NucleoInterno::ContextoActivo gl(*d_);
  std::vector<uint8_t> b;
  if (!leerArchivo(ruta, b) || b.empty()) return false;
  if (b.size() < d_->serialize_size()) return false;  // de otra versión o dañado
  return d_->unserialize(b.data(), b.size());
}

void Nucleo::reiniciar() {
  NucleoInterno::ContextoActivo gl(*d_);
  d_->reset();
}

void Nucleo::guardarPartida() {
  NucleoInterno& n = *d_;
  if (!n.juegoCargado) return;
  size_t tam = 0;
  uint8_t* mem = n.memoriaPartida(tam);
  if (!mem) return;
  if (n.ultimaPartida.size() == tam && std::memcmp(n.ultimaPartida.data(), mem, tam) == 0) return;
  if (escribirSeguro(n.rutaSav, mem, tam)) n.ultimaPartida.assign(mem, mem + tam);
}
