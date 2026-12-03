#include "app/App.h"

#include <SDL3/SDL.h>

#include <map>
#include <optional>
#include <sstream>

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "audio/Musica.h"
#include "core/Fondos.h"
#include "core/Idioma.h"
#include "core/Assets.h"
#include "core/Entrante.h"
#include "core/Importar.h"
#include "core/Incluidos.h"
#include "emu/Nucleo.h"
#include "emu/Nucleos.h"
#include "emu/Ritmo.h"
#include "version.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "input/Controles.h"
#include "library/Biblioteca.h"
#include "settings/Ajustes.h"
#include "ui/Tema.h"
#include "ui/Vistas.h"

namespace fs = std::filesystem;

std::string nombreVisibleAndroid(const std::string& uri);  // ArchivosAndroid.cpp

namespace {
// Lee un archivo de los assets del APK (en otras plataformas, relativo a la carpeta actual).
std::optional<std::vector<uint8_t>> leerAsset(const std::string& ruta) {
  size_t tam = 0;
  void* d = SDL_LoadFile(ruta.c_str(), &tam);
  if (!d) return std::nullopt;
  std::vector<uint8_t> v(static_cast<uint8_t*>(d), static_cast<uint8_t*>(d) + tam);
  SDL_free(d);
  return v;
}
}  // namespace

namespace {

constexpr int kFrecuencia = 48000;
constexpr int kBytesPorCuadroAudio = 4;  // estéreo S16
constexpr int kCuadrosAvanceRapido = 4;

enum class Modo { Biblioteca, Jugando, Pausa, Ajustes };

struct Opciones {
  std::string captura;      // estado a capturar
  fs::path salidaCaptura;
  fs::path datos;
  fs::path rom;
  std::vector<fs::path> agregar;
};

Opciones leerOpciones(int argc, char** argv) {
  Opciones o;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--captura" && i + 2 < argc) {
      o.captura = argv[++i];
      o.salidaCaptura = fs::u8path(argv[++i]);
    } else if (a == "--datos" && i + 1 < argc) {
      o.datos = fs::u8path(argv[++i]);
    } else if (a == "--rom" && i + 1 < argc) {
      o.rom = fs::u8path(argv[++i]);
    } else if (a == "--agregar" && i + 1 < argc) {
      o.agregar.push_back(fs::u8path(argv[++i]));
    }
  }
  return o;
}

class App {
 public:
  explicit App(Opciones o) : op_(std::move(o)) {}
  ~App();
  int ejecutar();

 private:
  bool iniciar();
  void procesarEventos();
  bool esCombinacionPausa(SDL_JoystickID id);
  void avanzarJuego(double dt);
  void dibujar();
  void agregarArchivos(const std::vector<fs::path>& archivos);
  // Android: lo elegido llega como content://; se copia con su nombre real a Datos/.entrante
  fs::path traer(const fs::path& p);
  void abrirDialogoAgregar();
  void jugar(const std::string& id);
  void salirDelJuego();
  // jugador > 0: se agrega "Jugador N" al aviso (multijugador local)
  void avisarControl(const char* prefijo, SDL_Gamepad* g, const char* sonido, int jugador = 0);
  void numerarControles();  // la luz de cada control muestra su número de jugador
  void actualizarEspacios();
  void aplicarPantallaCompleta();
  void aplicarVolumen();
  void dibujarJuego();
  bool capturar();
  void abrirDialogoMusica();
  void abrirDialogoPortada(const std::string& id);
  void ponerPortada(const std::string& id, const fs::path& imagen);
  void agregarMusica(const std::vector<fs::path>& archivos);
  void reproducir(const std::string& nombre);
  void actualizarMusica();
  void aplicarVolumenMusica();

  Opciones op_;
  SDL_Window* ventana_ = nullptr;
  SDL_Renderer* render_ = nullptr;
  SDL_AudioStream* audio_ = nullptr;
  SDL_Texture* texJuego_ = nullptr;
  fs::path base_, datos_;
  Tema tema_;
  std::unique_ptr<Biblioteca> bib_;
  Ajustes ajustes_;
  std::unique_ptr<Nucleo> emu_;
  std::vector<std::pair<Consola, InfoNucleo>> nucleos_;  // los que hay en Nucleos/, para "Acerca de"
  void actualizarTexturaJuego();
  Juego juego_;
  std::vector<SDL_Gamepad*> controles_;
  AvisoControl avisoControl_;
  // Controles táctiles: dedos apoyados (en coordenadas de ImGui) y si se muestran
  std::map<SDL_FingerID, std::pair<float, float>> dedos_;
  bool tactil_ = false;  // en Android, mientras no haya un control conectado
  uint32_t apretadosTactil_ = 0;
  ImVec2 posPausaTactil() const;
  float radioPausaTactil() const;
  Modo modo_ = Modo::Biblioteca;
  // Transición al entrar o salir de un juego: la pantalla del juego sube o baja
  enum class Transicion { Ninguna, Entrar, Salir };
  Transicion trans_ = Transicion::Ninguna;
  double reloj_ = 0, transInicio_ = 0;
  int juegoAncho_ = 0, juegoAlto_ = 0;
  std::vector<fs::path> pendientesFondo_;
  std::vector<fs::path> pendientesImportar_;
  std::string carpetaInicialImportar_;
  void abrirDialogoImportar();
  void importarAnteriores(const fs::path& carpeta);
  void dibujarPanelJuego(float desplazamiento);
  void abrirDialogoFondo();
  Modo modoAnterior_ = Modo::Biblioteca;
  void sonidoDeTransicion();
  void aplicarPersonalizacion();  // paquete de sonidos y colores propios de los ajustes
  void abrirCarpetaMisSonidos();
  std::string sonidosAplicados_ = "-";
  bool corriendo_ = true;
  double acumulado_ = 0;
  int espacio_ = 1;
  std::array<bool, 4> ocupado_{};
  EstadoVistaBiblioteca vistaBib_;
  EstadoVistaAjustes vistaAjustes_;
  std::vector<int16_t> bufAudio_ = std::vector<int16_t>(2 * 4096);

  std::mutex mutexPendientes_;
  std::vector<fs::path> pendientes_;  // archivos del diálogo (llega desde otro hilo)
  std::vector<fs::path> pendientesMusica_;
  std::string idPortadaPendiente_;              // juego que espera su portada (diálogo abierto)
  std::vector<fs::path> pendientesPortada_;
  // Música del menú
  std::unique_ptr<ListaMusica> musica_;
  std::unique_ptr<CancionMp3> cancion_;
  std::string cancionActual_;
  SDL_AudioStream* streamMusica_ = nullptr;
  std::vector<float> bufMusica_ = std::vector<float>(2 * 4096);
  bool dialogoAbierto_ = false;        // protegido por mutexPendientes_ al cerrarse
  int cuadrosCaptura_ = 0;
};

App::~App() {
  emu_.reset();  // guarda la partida
  if (bib_) guardarAjustes(datos_, ajustes_);
  if (texJuego_) SDL_DestroyTexture(texJuego_);
  tema_.liberar();
  if (ImGui::GetCurrentContext()) {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
  }
  for (auto* g : controles_) SDL_CloseGamepad(g);
  if (audio_) SDL_DestroyAudioStream(audio_);
  if (streamMusica_) SDL_DestroyAudioStream(streamMusica_);
  if (render_) SDL_DestroyRenderer(render_);
  if (ventana_) SDL_DestroyWindow(ventana_);
  SDL_Quit();
}

bool App::iniciar() {
  SDL_SetAppMetadata(kNombre, kVersion, "cr.gbua.emulador");
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
    SDL_Log("SDL_Init: %s", SDL_GetError());
    return false;
  }
  const char* b = SDL_GetBasePath();
  base_ = b ? fs::u8path(b) : fs::current_path();
#ifdef __APPLE__
  // En Mac la app no puede escribir dentro de sí misma: los datos van a
  // ~/Library/Application Support/Big Nemu/
  if (op_.datos.empty()) {
    char* pref = SDL_GetPrefPath(nullptr, "Big Nemu");
    datos_ = pref ? fs::u8path(pref) : base_ / "Datos";
    SDL_free(pref);
    // Versiones anteriores guardaban con otro nombre: se mudan una sola vez (la más reciente primero).
    // SDL ya creó la carpeta nueva vacía; si sigue vacía, se quita para poder mudar la vieja.
    fs::path nueva = datos_;
    while (!nueva.empty() && nueva.filename().empty()) nueva = nueva.parent_path();  // sin "/" final
    std::error_code ec;
    for (const char* nombreViejo : {"GBUA Emulator", "Game Boy Ultra Advance"}) {
      fs::path vieja = nueva.parent_path() / nombreViejo;
      if (fs::is_directory(vieja, ec) && fs::is_empty(nueva, ec)) {
        fs::remove(nueva, ec);
        migrarCarpetaDatos(vieja, nueva);
        fs::create_directories(nueva, ec);
        break;
      }
    }
  } else {
    datos_ = op_.datos;
  }
#elif defined(__ANDROID__)
  // Android: Datos en la carpeta interna de la app; el arte y lo incluido vienen dentro del APK
  // (lista.txt los nombra) y se copian a <interna>/base cuando cambia la versión.
  {
    char* pref = SDL_GetPrefPath(nullptr, "Big Nemu");
    fs::path interna = pref ? fs::u8path(pref) : fs::current_path();
    SDL_free(pref);
    datos_ = op_.datos.empty() ? interna / "Datos" : op_.datos;
    base_ = interna / "base";
    std::vector<std::string> lista;
    if (auto l = leerAsset("lista.txt")) {
      std::string texto(l->begin(), l->end()), linea;
      std::istringstream in(texto);
      while (std::getline(in, linea)) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        lista.push_back(linea);
      }
    }
    copiarAssets(lista, leerAsset, base_, kVersion);
  }
#else
  datos_ = op_.datos.empty() ? base_ / "Datos" : op_.datos;
#endif
  ajustes_ = cargarAjustes(datos_);
  fijarIdioma(idiomaDeCodigo(ajustes_.idioma));
  {
    // Abierto desde dentro del .zip: Windows lo copia a una carpeta temporal y se perdería todo.
    std::string b8 = base_.u8string();
    std::transform(b8.begin(), b8.end(), b8.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (op_.captura.empty() && b8.find("\\appdata\\local\\temp\\") != std::string::npos) {
      SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, kNombre,
                               T("Parece que abriste el programa desde dentro del .zip.\n\n"
                                 "Así no se guardan tus juegos ni tus partidas. Haz clic derecho en el .zip, "
                                 "elige \"Extraer todo\" y abre el programa desde la carpeta extraída."),
                               nullptr);
    }
  }
  bib_ = std::make_unique<Biblioteca>(datos_);
  vistaAjustes_.carpetaDatos = datos_.u8string();
  if (!bib_->sePuedeEscribir() && op_.captura.empty()) {
    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_WARNING, kNombre,
        T("No se puede guardar en la carpeta del programa, así que tus partidas no se guardarían.\n\n"
          "Mueve la carpeta del emulador a Documentos o al Escritorio y vuelve a abrirlo."),
        nullptr);
  }

  float dpi = 1.0f;
  if (SDL_DisplayID d = SDL_GetPrimaryDisplay()) dpi = SDL_GetDisplayContentScale(d);
  if (dpi <= 0) dpi = 1.0f;
  int ancho = (int)(1200 * dpi), alto = (int)(720 * dpi);
  SDL_Rect util;
  if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &util)) {  // pantallas chicas
    ancho = std::min(ancho, util.w - 40);
    alto = std::min(alto, util.h - 60);
  }
  SDL_WindowFlags banderas = SDL_WINDOW_RESIZABLE;
#ifdef __APPLE__
  banderas |= SDL_WINDOW_HIGH_PIXEL_DENSITY;  // nítido en pantallas Retina
#endif
#ifdef __ANDROID__
  SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight Portrait");
  SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // "atrás" lo maneja Big Nemu
  vistaBib_.tactil = true;
#endif
  ventana_ = SDL_CreateWindow(kNombre, ancho, alto, banderas);
  if (!ventana_) return false;
  SDL_SetWindowMinimumSize(ventana_, 640, 480);
  render_ = SDL_CreateRenderer(ventana_, nullptr);
  if (!render_) return false;
  SDL_SetRenderVSync(render_, 1);

  SDL_AudioSpec spec{SDL_AUDIO_S16, 2, kFrecuencia};
  audio_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
  if (audio_) SDL_ResumeAudioStreamDevice(audio_);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
  ImGui_ImplSDL3_InitForSDLRenderer(ventana_, render_);
  ImGui_ImplSDLRenderer3_Init(render_);
  musica_ = std::make_unique<ListaMusica>(datos_);
  {
    SDL_AudioSpec m{SDL_AUDIO_F32, 2, 44100};
    streamMusica_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &m, nullptr, nullptr);
  }
  tema_.cargar(render_, base_ / "Tema", dpi, datos_ / "Fondos");
  tema_.fijarMovimiento(ajustes_.fondoEnMovimiento);
  vistaBib_.fondoEnMovimiento = ajustes_.fondoEnMovimiento;
  vistaBib_.perfil = ajustes_.perfil;
  tema_.elegirFondo(ajustes_.fondo);
  aplicarPersonalizacion();
  aplicarVolumen();

  aplicarPantallaCompleta();
  aplicarVolumenMusica();
  {
    // juego y canción de fábrica (la canción también llega a quien actualiza)
    int antes = ajustes_.musicaIncluida + (ajustes_.incluidosAgregados ? 100 : 0);
    agregarIncluidos(base_ / "Incluidos", *bib_, *musica_, ajustes_);
    for (Consola c : {Consola::GBA, Consola::NES, Consola::SNES, Consola::N64})
      if (auto i = leerInfoNucleo(rutaNucleo(base_ / "Nucleos", c))) nucleos_.push_back({c, *i});
    vistaAjustes_.nucleos = nucleos_;
    if (antes != ajustes_.musicaIncluida + (ajustes_.incluidosAgregados ? 100 : 0)) guardarAjustes(datos_, ajustes_);
  }
  if (!musica_->canciones().empty()) {
    auto c = musica_->canciones();
    reproducir(std::find(c.begin(), c.end(), ajustes_.cancion) != c.end() ? ajustes_.cancion : c[0]);
  }
  if (!op_.agregar.empty()) agregarArchivos(op_.agregar);
  if (!op_.rom.empty()) {
    bib_->agregar(op_.rom);
    std::string err;
    if (auto r = cargarRom(op_.rom, err)) {
      char id[9];
      std::snprintf(id, sizeof id, "%08x", r->crc32);
      jugar(id);
    }
  }
  if (op_.captura == "pausa" && emu_) modo_ = Modo::Pausa;
  if (op_.captura == "ajustes") modo_ = Modo::Ajustes;
  if (op_.captura == "controles") {
    modo_ = Modo::Ajustes;
    vistaAjustes_.abrirControles = true;
    vistaAjustes_.grupoControles = 3;
  }
  if (op_.captura == "acerca") {
    modo_ = Modo::Ajustes;
    vistaAjustes_.abrirAcercaDe = true;
  }
  return true;
}

void App::aplicarPantallaCompleta() { SDL_SetWindowFullscreen(ventana_, ajustes_.pantallaCompleta); }

void App::aplicarVolumen() {
  float g = ajustes_.volumen / 100.0f;
  if (audio_) SDL_SetAudioStreamGain(audio_, g);
  tema_.volumenSonidos(g);
}

void App::agregarArchivos(const std::vector<fs::path>& archivos) {
  int ok = 0, ya = 0, malos = 0;
  std::string unico;
  for (const auto& a : archivos) {
    auto r = bib_->agregar(a);
    if (r.ok) ++ok;
    else if (r.mensaje == "Ese juego ya está en tu biblioteca.") ++ya;
    else ++malos;
    unico = r.mensaje;
  }
  std::string m = archivos.size() == 1 ? Tm(unico) : resumenJuegos(ok, ya, malos);
  vistaBib_.avisar(m, ImGui::GetCurrentContext() ? ImGui::GetTime() : 0);
  tema_.sonar(ok > 0 ? "agregado" : "error");
}

void App::abrirDialogoAgregar() {
  if (dialogoAbierto_) return;
  dialogoAbierto_ = true;
  // SDL usa los filtros hasta que se cierra el diálogo: deben vivir más allá de esta función
  static SDL_DialogFileFilter filtros[1];
  filtros[0] = {T("Juegos de GBA, GB, GBC, NES, SNES y N64"), "gba;gb;gbc;nes;sfc;smc;z64;v64;n64;zip"};
  SDL_ShowOpenFileDialog(
      [](void* yo, const char* const* lista, int) {
        auto* app = static_cast<App*>(yo);
        std::lock_guard<std::mutex> l(app->mutexPendientes_);
        app->dialogoAbierto_ = false;
        if (!lista) return;
        for (; *lista; ++lista) app->pendientes_.push_back(fs::u8path(*lista));
      },
      this, ventana_, filtros, 1, nullptr, true);
}

void App::actualizarEspacios() {
  for (int i = 0; i < 4; ++i) ocupado_[i] = fs::exists(bib_->rutaEstado(juego_, i + 1));
}

void App::jugar(const std::string& id) {
  const Juego* j = bib_->buscar(id);
  if (!j) return;
  std::string err;
  auto rom = cargarRom(bib_->rutaRom(*j), err);
  if (!rom) {
    vistaBib_.avisar(Tm(err), ImGui::GetTime());
    tema_.sonar("error");
    return;
  }
  emu_.reset();  // solo puede haber un núcleo abierto a la vez
  emu_ = Nucleo::abrir(rutaNucleo(base_ / "Nucleos", rom->consola), *rom, bib_->rutaPartida(*j), err);
  if (!emu_) {
    vistaBib_.avisar(Tm(err), ImGui::GetTime());
    tema_.sonar("error");
    return;
  }
  juego_ = *j;
  bib_->marcarJugado(id);
  if (texJuego_) SDL_DestroyTexture(texJuego_);
  texJuego_ = nullptr;
  actualizarTexturaJuego();
  if (audio_) {
    SDL_ClearAudioStream(audio_);
    SDL_AudioSpec origen{SDL_AUDIO_S16, 2, emu_->frecuenciaAudio()};  // cada núcleo trae su frecuencia
    SDL_SetAudioStreamFormat(audio_, &origen, nullptr);
    SDL_SetAudioStreamFrequencyRatio(audio_, 1.0f);
  }
  acumulado_ = 0;
  espacio_ = 1;
  actualizarEspacios();
  SDL_SetWindowTitle(ventana_, (juego_.titulo + " - " + kNombre).c_str());
  juegoAncho_ = emu_->ancho();
  juegoAlto_ = emu_->alto();
  modo_ = Modo::Jugando;
  trans_ = Transicion::Entrar;
  transInicio_ = reloj_;
}

void App::salirDelJuego() {
  emu_.reset();  // guarda la partida; la textura con el último cuadro se queda para la transición
  trans_ = Transicion::Salir;
  transInicio_ = reloj_;
  if (audio_) SDL_ClearAudioStream(audio_);
  SDL_SetWindowTitle(ventana_, kNombre);
  modo_ = Modo::Biblioteca;
  vistaBib_.seleccionado = juego_.id;
  vistaBib_.enfocarAlAbrir = true;
}

void App::aplicarVolumenMusica() {
  if (streamMusica_) SDL_SetAudioStreamGain(streamMusica_, ajustes_.volumenMusica / 100.0f);
}

void App::reproducir(const std::string& nombre) {
  cancion_.reset();
  cancionActual_.clear();
  if (streamMusica_) SDL_ClearAudioStream(streamMusica_);
  if (nombre.empty()) return;
  cancion_ = CancionMp3::abrir(musica_->ruta(nombre));
  if (!cancion_) return;
  cancionActual_ = nombre;
  if (streamMusica_) {
    SDL_AudioSpec spec{SDL_AUDIO_F32, cancion_->canales(), cancion_->frecuencia()};
    SDL_SetAudioStreamFormat(streamMusica_, &spec, nullptr);
  }
  if (ajustes_.cancion != nombre) {
    ajustes_.cancion = nombre;
    guardarAjustes(datos_, ajustes_);
  }
}

// La música suena en la biblioteca y en los ajustes; se pausa durante el juego.
void App::actualizarMusica() {
  if (!streamMusica_) return;
  bool debeSonar = ajustes_.musicaActiva && cancion_ && (modo_ == Modo::Biblioteca || modo_ == Modo::Ajustes);
  if (!debeSonar) {
    SDL_PauseAudioStreamDevice(streamMusica_);
    return;
  }
  SDL_ResumeAudioStreamDevice(streamMusica_);
  int bytesPorSeg = cancion_->frecuencia() * cancion_->canales() * (int)sizeof(float);
  for (int intentos = 0; intentos < 4 && SDL_GetAudioStreamQueued(streamMusica_) < bytesPorSeg / 3; ++intentos) {
    size_t maxCuadros = bufMusica_.size() / (size_t)cancion_->canales();
    size_t n = cancion_->leer(bufMusica_.data(), maxCuadros);
    if (n == 0) {  // terminó: pasa a la siguiente (o repite si es la única)
      reproducir(cancionAlTerminar(*musica_, cancionActual_, ajustes_.musicaRepetir));
      if (!cancion_) return;
      bytesPorSeg = cancion_->frecuencia() * cancion_->canales() * (int)sizeof(float);
      continue;
    }
    SDL_PutAudioStreamData(streamMusica_, bufMusica_.data(), (int)(n * cancion_->canales() * sizeof(float)));
  }
}

void App::agregarMusica(const std::vector<fs::path>& archivos) {
  int ok = 0, malos = 0;
  std::string unico;
  for (const auto& a : archivos) {
    auto r = musica_->agregar(a);
    (r.ok ? ok : malos)++;
    unico = r.mensaje;
  }
  std::string m = archivos.size() == 1 ? Tm(unico) : resumenCanciones(ok, malos);
  vistaBib_.avisar(m, ImGui::GetTime());
  tema_.sonar(ok > 0 ? "agregado" : "error");
  if (!cancion_ && ok > 0) reproducir(musica_->siguiente(""));
}

void App::ponerPortada(const std::string& id, const fs::path& imagen) {
  const Juego* j = bib_->buscar(id);
  if (!j) return;
  tema_.olvidarPortada(bib_->rutaPortada(*j));
  auto r = bib_->ponerPortada(id, imagen);
  tema_.olvidarPortada(bib_->rutaPortada(*j));
  vistaBib_.avisar(Tm(r.mensaje), ImGui::GetTime());
  tema_.sonar(r.ok ? "agregado" : "error");
}

void App::abrirDialogoPortada(const std::string& id) {
  if (dialogoAbierto_) return;
  dialogoAbierto_ = true;
  idPortadaPendiente_ = id;
  static SDL_DialogFileFilter filtros[1];
  filtros[0] = {T("Imágenes PNG o JPG"), "png;jpg;jpeg"};
  SDL_ShowOpenFileDialog(
      [](void* yo, const char* const* lista, int) {
        auto* app = static_cast<App*>(yo);
        std::lock_guard<std::mutex> l(app->mutexPendientes_);
        app->dialogoAbierto_ = false;
        if (lista && *lista) app->pendientesPortada_.push_back(fs::u8path(*lista));
      },
      this, ventana_, filtros, 1, nullptr, false);
}

void App::abrirDialogoFondo() {
  if (dialogoAbierto_) return;
  dialogoAbierto_ = true;
  static SDL_DialogFileFilter filtros[1];
  filtros[0] = {T("Imágenes PNG, JPG o GIF"), "png;jpg;jpeg;gif"};
  SDL_ShowOpenFileDialog(
      [](void* yo, const char* const* lista, int) {
        auto* app = static_cast<App*>(yo);
        std::lock_guard<std::mutex> l(app->mutexPendientes_);
        app->dialogoAbierto_ = false;
        if (!lista) return;
        for (; *lista; ++lista) app->pendientesFondo_.push_back(fs::u8path(*lista));
      },
      this, ventana_, filtros, 1, nullptr, true);
}

void App::abrirDialogoImportar() {
  if (dialogoAbierto_) return;
#ifdef __APPLE__
  // En Mac, GBUA guardaba todo en ~/Library/Application Support: el diálogo abre ahí
  if (const char* home = SDL_getenv_unsafe("HOME")) carpetaInicialImportar_ = std::string(home) + "/Library/Application Support";
#endif
  dialogoAbierto_ = true;
  SDL_ShowOpenFolderDialog(
      [](void* yo, const char* const* lista, int) {
        auto* app = static_cast<App*>(yo);
        std::lock_guard<std::mutex> l(app->mutexPendientes_);
        app->dialogoAbierto_ = false;
        if (lista && *lista) app->pendientesImportar_.push_back(fs::u8path(*lista));
      },
      this, ventana_, carpetaInicialImportar_.empty() ? nullptr : carpetaInicialImportar_.c_str(), false);
}

void App::importarAnteriores(const fs::path& carpeta) {
  ResultadoImportar r = importarDatosAnteriores(carpeta, *bib_, *musica_);
  if (!r.encontrado) {
    vistaBib_.avisar(T("Esa carpeta no tiene datos de una versión anterior. Elige la carpeta del programa viejo o su carpeta Datos."),
                     ImGui::GetTime());
    tema_.sonar("error");
    return;
  }
  bib_ = std::make_unique<Biblioteca>(datos_);  // recarga para que se vean las portadas traídas
  std::string m = idiomaActual() == Idioma::EN
                      ? "Done: " + std::to_string(r.juegos) + " games, " + std::to_string(r.partidas) +
                            " saves and " + std::to_string(r.canciones) + " songs brought over."
                      : "Listo: se trajeron " + std::to_string(r.juegos) + " juegos, " + std::to_string(r.partidas) +
                            " partidas y " + std::to_string(r.canciones) + " canciones.";
  vistaBib_.avisar(m, ImGui::GetTime());
  tema_.sonar("agregado");
  if (cancionActual_.empty() && !musica_->canciones().empty()) reproducir(musica_->canciones()[0]);
}

void App::abrirDialogoMusica() {
  if (dialogoAbierto_) return;
  dialogoAbierto_ = true;
  static SDL_DialogFileFilter filtros[1];
  filtros[0] = {T("Canciones MP3"), "mp3"};
  SDL_ShowOpenFileDialog(
      [](void* yo, const char* const* lista, int) {
        auto* app = static_cast<App*>(yo);
        std::lock_guard<std::mutex> l(app->mutexPendientes_);
        app->dialogoAbierto_ = false;
        if (!lista) return;
        for (; *lista; ++lista) app->pendientesMusica_.push_back(fs::u8path(*lista));
      },
      this, ventana_, filtros, 1, nullptr, true);
}

// Select (Back) + Start a la vez abre o cierra la pausa. El botón Guía/Xbox
// también, pero en Windows la Xbox Game Bar suele quedarse con él.
bool App::esCombinacionPausa(SDL_JoystickID id) {
  SDL_Gamepad* g = SDL_GetGamepadFromID(id);
  return g && SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_BACK) && SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_START);
}

void App::procesarEventos() {
  SDL_Event ev;
  std::vector<fs::path> soltados;
  while (SDL_PollEvent(&ev)) {
    bool capturando = modo_ == Modo::Ajustes &&
                      (!vistaAjustes_.esperandoTecla.empty() || !vistaAjustes_.esperandoControl.empty());
    if (!capturando) ImGui_ImplSDL3_ProcessEvent(&ev);
    switch (ev.type) {
      case SDL_EVENT_QUIT:
        corriendo_ = false;
        break;
      case SDL_EVENT_DROP_FILE:
        if (ev.drop.data) soltados.push_back(fs::u8path(ev.drop.data));
        break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND:
        // Android puede cerrar la app en segundo plano: se guarda todo antes
        if (emu_) {
          emu_->guardarPartida();
          emu_->guardarEstado(bib_->rutaEstado(juego_, 0));  // estado automático (no ocupa los 4 espacios)
          if (modo_ == Modo::Jugando) modo_ = Modo::Pausa;
        }
        guardarAjustes(datos_, ajustes_);
        break;
      case SDL_EVENT_FINGER_DOWN:
      case SDL_EVENT_FINGER_MOTION: {
        const ImVec2 t = ImGui::GetIO().DisplaySize;
        float x = ev.tfinger.x * t.x, y = ev.tfinger.y * t.y;
        dedos_[ev.tfinger.fingerID] = {x, y};
        if (ev.type == SDL_EVENT_FINGER_DOWN && tactil_ && modo_ == Modo::Jugando) {
          ImVec2 p = posPausaTactil();
          float r = radioPausaTactil() * 1.3f;
          if ((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y) < r * r) {
            modo_ = Modo::Pausa;
            tema_.sonar("pausa");
          }
        }
        break;
      }
      case SDL_EVENT_FINGER_UP:
      case SDL_EVENT_FINGER_CANCELED:
        dedos_.erase(ev.tfinger.fingerID);
        break;
      case SDL_EVENT_GAMEPAD_ADDED:
        if (SDL_Gamepad* g = SDL_OpenGamepad(ev.gdevice.which)) {
          controles_.push_back(g);
          numerarControles();
          avisarControl(u8"Control conectado: ", g, "agregado", (int)controles_.size());
        }
        break;
      case SDL_EVENT_GAMEPAD_REMOVED:
        for (auto it = controles_.begin(); it != controles_.end(); ++it) {
          if (SDL_GetGamepadID(*it) == ev.gdevice.which) {
            avisarControl(u8"Control desconectado: ", *it, "volver");
            SDL_CloseGamepad(*it);
            controles_.erase(it);
            numerarControles();
            if (modo_ == Modo::Jugando) modo_ = Modo::Pausa;
            break;
          }
        }
        break;
      case SDL_EVENT_GAMEPAD_AXIS_MOTION:  // los gatillos son ejes: se capturan al apretarlos a fondo
        if (capturando && !vistaAjustes_.esperandoControl.empty() && ev.gaxis.value > 24000) {
          if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) vistaAjustes_.botonCapturado = kGatilloIzquierdo;
          if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) vistaAjustes_.botonCapturado = kGatilloDerecho;
        }
        break;
      case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        if (capturando && !vistaAjustes_.esperandoControl.empty()) {
          vistaAjustes_.botonCapturado = ev.gbutton.button;
        } else if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE || esCombinacionPausa(ev.gbutton.which)) {
          if (modo_ == Modo::Jugando) modo_ = Modo::Pausa;
          else if (modo_ == Modo::Pausa) modo_ = Modo::Jugando;
        } else if (modo_ == Modo::Pausa && ev.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) {
          modo_ = Modo::Jugando;
        }
        break;
      case SDL_EVENT_KEY_DOWN: {
        if (ev.key.repeat) break;
        if (capturando) {
          if (ev.key.scancode == SDL_SCANCODE_ESCAPE) {
            vistaAjustes_.esperandoTecla.clear();
            vistaAjustes_.esperandoControl.clear();
          } else if (!vistaAjustes_.esperandoTecla.empty()) {
            vistaAjustes_.teclaCapturada = ev.key.scancode;
          }
          break;
        }
        bool pantallaCompleta = ev.key.scancode == SDL_SCANCODE_F11;
#ifdef __APPLE__
        // En Mac F11 suele ser "mostrar escritorio": también Cmd+Ctrl+F, como en las apps de Apple
        pantallaCompleta |= ev.key.scancode == SDL_SCANCODE_F && (ev.key.mod & SDL_KMOD_GUI) && (ev.key.mod & SDL_KMOD_CTRL);
#endif
        if (pantallaCompleta) {
          ajustes_.pantallaCompleta = !ajustes_.pantallaCompleta;
          aplicarPantallaCompleta();
          guardarAjustes(datos_, ajustes_);
        } else if (ev.key.scancode == SDL_SCANCODE_ESCAPE || ev.key.scancode == SDL_SCANCODE_AC_BACK) {
          // Esc en la PC y el botón "atrás" del celular hacen lo mismo
          if (modo_ == Modo::Biblioteca && ev.key.scancode == SDL_SCANCODE_AC_BACK && !vistaBib_.carpeta.empty())
            vistaBib_.carpeta.clear();
          if (modo_ == Modo::Jugando) modo_ = Modo::Pausa;
          else if (modo_ == Modo::Pausa) modo_ = Modo::Jugando;
          else if (modo_ == Modo::Ajustes) {
            modo_ = Modo::Biblioteca;
            guardarAjustes(datos_, ajustes_);
          }
        }
        break;
      }
      default:
        break;
    }
  }
  std::vector<fs::path> canciones;
  {
    std::lock_guard<std::mutex> l(mutexPendientes_);
    soltados.insert(soltados.end(), pendientes_.begin(), pendientes_.end());
    pendientes_.clear();
    canciones.swap(pendientesMusica_);
    for (const auto& p : pendientesPortada_) ponerPortada(idPortadaPendiente_, traer(p));
    pendientesPortada_.clear();
  }
  std::vector<fs::path> fondosNuevos;
  {
    std::lock_guard<std::mutex> l(mutexPendientes_);
    fondosNuevos.swap(pendientesFondo_);
  }
  std::vector<fs::path> aImportar;
  {
    std::lock_guard<std::mutex> l(mutexPendientes_);
    aImportar.swap(pendientesImportar_);
  }
  for (const auto& c : aImportar) importarAnteriores(c);
  for (auto* lista : {&soltados, &canciones, &fondosNuevos})
    for (auto& p : *lista) p = traer(p);
  for (auto it = soltados.begin(); it != soltados.end();) {  // los .mp3 soltados van a la música
    std::string e = it->extension().u8string();
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (e == ".mp3") {
      canciones.push_back(*it);
      it = soltados.erase(it);
    } else if (e == ".gif") {  // GIF soltado: fondo animado
      fondosNuevos.push_back(*it);
      it = soltados.erase(it);
    } else if (e == ".png" || e == ".jpg" || e == ".jpeg") {  // imagen soltada: portada del juego elegido
      std::string id = !vistaBib_.conFoco.empty() ? vistaBib_.conFoco : vistaBib_.seleccionado;
      if (modo_ == Modo::Biblioteca && !id.empty()) ponerPortada(id, *it);
      else vistaBib_.avisar(T("Selecciona un juego y vuelve a soltar la imagen para usarla de portada."), ImGui::GetTime());
      it = soltados.erase(it);
    } else {
      ++it;
    }
  }
  if (!canciones.empty()) agregarMusica(canciones);
  for (const auto& f : fondosNuevos) {
    auto r = agregarFondoPropio(datos_ / "Fondos", f);
    if (r.ok) {
      tema_.recargarFondos();
      tema_.elegirFondo(r.nombre);
      ajustes_.fondo = r.nombre;
      guardarAjustes(datos_, ajustes_);
    }
    vistaBib_.avisar(Tm(r.mensaje), ImGui::GetTime());
    tema_.sonar(r.ok ? "agregado" : "error");
  }
  if (!soltados.empty()) {
    if (modo_ != Modo::Biblioteca) {
      vistaBib_.avisar(T("Vuelve a la biblioteca para agregar juegos."), ImGui::GetTime());
    } else {
      agregarArchivos(soltados);
    }
  }
  std::error_code ec;
  if (fs::exists(datos_ / ".entrante", ec)) fs::remove_all(datos_ / ".entrante", ec);  // copias ya usadas
}

fs::path App::traer(const fs::path& p) {
  std::string u = p.u8string();
  if (!esRutaDeContenido(u)) return p;
  auto copia = copiarEntrante(u, nombreVisibleAndroid(u), datos_ / ".entrante");
  return copia ? *copia : p;
}

void App::avanzarJuego(double dt) {
  if (modo_ != Modo::Jugando || !emu_) return;
  const bool* teclado = SDL_GetKeyboardState(nullptr);
  // Multijugador local: el teclado, la pantalla táctil y el primer control son el jugador 1;
  // el segundo control es el jugador 2, y así (según cuántos admita la consola).
  const auto jugadores = repartirControles(juego_.consola, controles_);
  uint32_t botones = botonesDesde(ajustes_, juego_.consola, teclado, jugadores[0]);
  for (size_t p = 1; p < jugadores.size(); ++p)
    emu_->fijarBotonesJugador((unsigned)p, botonesDesde(ajustes_, juego_.consola, nullptr, jugadores[p]));
  apretadosTactil_ = 0;
  if (tactil_) {
    std::vector<std::pair<float, float>> dedos;
    for (const auto& [id, p] : dedos_) dedos.push_back(p);
    const ImVec2 t = ImGui::GetIO().DisplaySize;
    apretadosTactil_ = botonesTactiles(distribucionTactil(juego_.consola, t.x, t.y, tema_.escalaDpi()), dedos);
    botones |= apretadosTactil_;
  }
  if (juego_.consola == Consola::N64) {
    for (size_t p = 0; p < jugadores.size(); ++p) {
      auto ej = ejesDesde(ajustes_, juego_.consola, p == 0 ? teclado : nullptr, jugadores[p]);
      emu_->fijarEjes((unsigned)p, ej[0], ej[1], ej[2], ej[3]);
    }
  }
  bool rapido = teclado[SDL_SCANCODE_SPACE];

  auto ejecutar = [&](bool conAudio) {
    emu_->ejecutarCuadro(botones);
    size_t n;
    while ((n = emu_->leerAudio(bufAudio_.data(), bufAudio_.size() / 2)) > 0) {
      if (conAudio && audio_) SDL_PutAudioStreamData(audio_, bufAudio_.data(), (int)(n * kBytesPorCuadroAudio));
    }
  };

  if (rapido) {
    if (audio_) SDL_ClearAudioStream(audio_);
    for (int i = 0; i < kCuadrosAvanceRapido; ++i) ejecutar(false);
    acumulado_ = 0;
  } else {
    acumulado_ += dt * emu_->cuadrosPorSegundo();
    if (acumulado_ > 3) acumulado_ = 1;  // tras una pausa larga, no correr de golpe
    int hechos = 0;
    while (acumulado_ >= 1 && hechos < 3) {
      ejecutar(true);
      acumulado_ -= 1;
      ++hechos;
    }
    if (audio_) {
      double cola = SDL_GetAudioStreamQueued(audio_) / (double)(emu_->frecuenciaAudio() * kBytesPorCuadroAudio);
      if (cola > kColaEmergencia) {
        SDL_ClearAudioStream(audio_);  // solo tras un atasco grande (p. ej. la ventana se movió)
      } else {
        SDL_SetAudioStreamFrequencyRatio(audio_, (float)razonFrecuencia(cola));
        if (necesitaCuadroExtra(cola) && hechos < 3) ejecutar(true);
      }
    }
  }
  actualizarTexturaJuego();
  SDL_UpdateTexture(texJuego_, nullptr, emu_->imagen(), emu_->ancho() * 4);
}

// La imagen puede cambiar de tamaño en pleno juego (p. ej. SNES en alta resolución).
void App::actualizarTexturaJuego() {
  float w = 0, h = 0;
  if (texJuego_) SDL_GetTextureSize(texJuego_, &w, &h);
  if (texJuego_ && (int)w == emu_->ancho() && (int)h == emu_->alto()) return;
  if (texJuego_) SDL_DestroyTexture(texJuego_);
  texJuego_ = SDL_CreateTexture(render_, SDL_PIXELFORMAT_XBGR8888, SDL_TEXTUREACCESS_STREAMING, emu_->ancho(),
                                emu_->alto());
  SDL_SetTextureScaleMode(texJuego_, ajustes_.suavizado ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
  juegoAncho_ = emu_->ancho();
  juegoAlto_ = emu_->alto();
}

void App::dibujarJuego() { dibujarPanelJuego(0); }

// Pantalla del juego (fondo negro + imagen centrada), desplazada hacia abajo "desplazamiento" píxeles.
void App::dibujarPanelJuego(float desp) {
  if (!texJuego_ || juegoAncho_ <= 0) return;
  int w, h;
  SDL_GetRenderOutputSize(render_, &w, &h);
  SDL_FRect panel{0, desp, (float)w, (float)h};
  SDL_SetRenderDrawColor(render_, 0, 0, 0, 255);
  SDL_RenderFillRect(render_, &panel);
  if (desp > 0) {  // borde de luz en el canto superior mientras se mueve
    uint32_t c = tema_.config().colores.acento;
    SDL_SetRenderDrawColor(render_, c >> 24, (c >> 16) & 0xFF, (c >> 8) & 0xFF, 255);
    SDL_FRect borde{0, desp, (float)w, 3};
    SDL_RenderFillRect(render_, &borde);
  }
  float ew = (float)juegoAncho_, eh = (float)juegoAlto_;
  float s = std::min(w / ew, h / eh);
  if (ajustes_.escala >= 2) s = std::min(s, (float)ajustes_.escala);
  SDL_FRect r{(w - ew * s) / 2, desp + (h - eh * s) / 2, ew * s, eh * s};
  SDL_RenderTexture(render_, texJuego_, nullptr, &r);
}

void App::numerarControles() {
  for (size_t i = 0; i < controles_.size(); ++i) SDL_SetGamepadPlayerIndex(controles_[i], (int)i);
}

void App::avisarControl(const char* prefijo, SDL_Gamepad* g, const char* sonido, int jugador) {
  const char* nombre = SDL_GetGamepadName(g);
  std::string texto = Tm(std::string(prefijo) + (nombre && *nombre ? nombre : T("control")));
  if (jugador > 1) texto += "  \xc2\xb7  " + std::string(T("Jugador")) + " " + std::to_string(jugador);
  avisoControl_ = {texto,
                   estiloControl(SDL_GetGamepadType(g)), std::string(prefijo).find("desconectado") == std::string::npos,
                   ImGui::GetTime()};
  tema_.sonar(sonido);
}

ImVec2 App::posPausaTactil() const {
  return ImVec2(ImGui::GetIO().DisplaySize.x / 2, radioPausaTactil() * 1.4f);
}
float App::radioPausaTactil() const { return 22.f * tema_.escalaDpi(); }

void App::dibujar() {
  SDL_SetRenderDrawColor(render_, 0, 0, 0, 255);
  SDL_RenderClear(render_);
  constexpr double kDuracionTransicion = 0.45;
  double avance = progresoTransicion(reloj_ - transInicio_, kDuracionTransicion);
  if (trans_ != Transicion::Ninguna && avance >= 1.0) {
    if (trans_ == Transicion::Salir && !emu_ && texJuego_) {
      SDL_DestroyTexture(texJuego_);
      texJuego_ = nullptr;
    }
    trans_ = Transicion::Ninguna;
  }
  if ((modo_ == Modo::Jugando || modo_ == Modo::Pausa) && trans_ != Transicion::Entrar) dibujarJuego();

  ImGuiIO& io = ImGui::GetIO();
  if (modo_ == Modo::Jugando) io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
  else io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

  ImGui_ImplSDLRenderer3_NewFrame();
  ImGui_ImplSDL3_NewFrame();
  ImGui::NewFrame();

  switch (modo_) {
    case Modo::Biblioteca: {
      InfoMusica info;
      info.canciones = musica_->canciones();
      info.actual = cancionActual_;
      info.repetir = ajustes_.musicaRepetir;
      info.sonando = ajustes_.musicaActiva && cancion_;
      info.volumen = ajustes_.volumenMusica;
      AccionBiblioteca a = dibujarBiblioteca(*bib_, vistaBib_, tema_, info);
      switch (a.tipo) {
        case AccionBiblioteca::AgregarMusica: abrirDialogoMusica(); break;
        case AccionBiblioteca::MusicaPausar:
          ajustes_.musicaActiva = !(ajustes_.musicaActiva && cancion_);
          if (ajustes_.musicaActiva && !cancion_) reproducir(musica_->siguiente(cancionActual_));
          guardarAjustes(datos_, ajustes_);
          break;
        case AccionBiblioteca::MusicaModo:
          ajustes_.musicaRepetir = !ajustes_.musicaRepetir;
          guardarAjustes(datos_, ajustes_);
          vistaBib_.avisar(ajustes_.musicaRepetir ? T("La canción se va a repetir.")
                                                  : T("Al terminar, sigue la próxima canción."),
                           ImGui::GetTime());
          break;
        case AccionBiblioteca::MusicaSiguiente: reproducir(musica_->siguiente(cancionActual_)); break;
        case AccionBiblioteca::MusicaElegir:
          ajustes_.musicaActiva = true;
          reproducir(a.id);
          break;
        case AccionBiblioteca::MusicaQuitar: {
          bool eraActual = a.id == cancionActual_;
          std::string sig = musica_->siguiente(a.id);
          if (eraActual) reproducir("");
          musica_->quitar(a.id);
          if (eraActual && sig != a.id) reproducir(sig);
          break;
        }
        case AccionBiblioteca::MusicaVolumen:
          ajustes_.volumenMusica = info.volumen;
          aplicarVolumenMusica();
          guardarAjustes(datos_, ajustes_);
          break;
        default: break;
      }
      if (a.tipo == AccionBiblioteca::Jugar) jugar(a.id);
      else if (a.tipo == AccionBiblioteca::Agregar) abrirDialogoAgregar();
      else if (a.tipo == AccionBiblioteca::AbrirAjustes) modo_ = Modo::Ajustes;
      else if (a.tipo == AccionBiblioteca::CerrarPrograma) corriendo_ = false;
      else if (a.tipo == AccionBiblioteca::GuardarPerfil || a.tipo == AccionBiblioteca::BorrarPerfil) {
        ajustes_.perfil = a.tipo == AccionBiblioteca::GuardarPerfil ? a.perfil : Perfil{};
        vistaBib_.perfil = ajustes_.perfil;
        guardarAjustes(datos_, ajustes_);
        tema_.sonar(a.tipo == AccionBiblioteca::GuardarPerfil ? "agregado" : "volver");
      }  // al salir se guarda todo
      else if (a.tipo == AccionBiblioteca::JuegosGratis) {
        SDL_OpenURL("https://hh.gbdev.io/");
        vistaBib_.avisar(T("Abriendo Homebrew Hub en tu navegador. Descarga el juego y arrástralo aquí."),
                         ImGui::GetTime());
      } else if (a.tipo == AccionBiblioteca::CambiarIdioma) {
        fijarIdioma(idiomaActual() == Idioma::ES ? Idioma::EN : Idioma::ES);
        ajustes_.idioma = codigoDeIdioma(idiomaActual());
        guardarAjustes(datos_, ajustes_);
        tema_.sonar("elegir");
      } else if (a.tipo == AccionBiblioteca::PonerPortada) {
        abrirDialogoPortada(a.id);
      } else if (a.tipo == AccionBiblioteca::CrearCarpeta || a.tipo == AccionBiblioteca::RenombrarCarpeta) {
        auto r = a.tipo == AccionBiblioteca::CrearCarpeta ? bib_->crearCarpeta(a.texto)
                                                          : bib_->renombrarCarpeta(a.id, a.texto);
        if (!r.ok) {  // vuelve a pedir el nombre con el error a la vista
          vistaBib_.errorCarpeta = r.mensaje;
          vistaBib_.pedirNombreCarpeta = true;
          vistaBib_.renombrando = a.tipo == AccionBiblioteca::RenombrarCarpeta ? a.id : "";
          tema_.sonar("error");
        } else {
          if (a.tipo == AccionBiblioteca::CrearCarpeta && !a.id.empty()) bib_->moverACarpeta(a.id, r.mensaje);
          if (a.tipo == AccionBiblioteca::RenombrarCarpeta && vistaBib_.carpeta == a.id) vistaBib_.carpeta = r.mensaje;
          if (a.tipo == AccionBiblioteca::CrearCarpeta && a.id.empty()) vistaBib_.carpeta = r.mensaje;
          vistaBib_.moverAlCrear.clear();
          tema_.sonar("agregado");
        }
      } else if (a.tipo == AccionBiblioteca::BorrarCarpeta) {
        bib_->borrarCarpeta(a.id);
        vistaBib_.avisar(Tm("Se borró la carpeta " + a.id), ImGui::GetTime());
      } else if (a.tipo == AccionBiblioteca::MoverACarpeta) {
        bib_->moverACarpeta(a.id, a.texto);
        tema_.sonar("agregado");
      } else if (a.tipo == AccionBiblioteca::QuitarPortada) {
        if (const Juego* j = bib_->buscar(a.id)) tema_.olvidarPortada(bib_->rutaPortada(*j));
        bib_->quitarPortada(a.id);
      } else if (a.tipo == AccionBiblioteca::AgregarFondo) {
        abrirDialogoFondo();
      } else if (a.tipo == AccionBiblioteca::QuitarFondo) {
        quitarFondoPropio(datos_ / "Fondos", a.id);
        tema_.recargarFondos();
        ajustes_.fondo = tema_.nombreFondo();
        guardarAjustes(datos_, ajustes_);
      } else if (a.tipo == AccionBiblioteca::MovimientoFondo) {
        ajustes_.fondoEnMovimiento = !ajustes_.fondoEnMovimiento;
        tema_.fijarMovimiento(ajustes_.fondoEnMovimiento);
        vistaBib_.fondoEnMovimiento = ajustes_.fondoEnMovimiento;
        guardarAjustes(datos_, ajustes_);
      } else if (a.tipo == AccionBiblioteca::ElegirFondo) {
        tema_.elegirFondo(a.id);
        ajustes_.fondo = tema_.nombreFondo();
        guardarAjustes(datos_, ajustes_);
        tema_.sonar("elegir");
      }
      else if (a.tipo == AccionBiblioteca::Eliminar) {
        std::string t = bib_->buscar(a.id) ? bib_->buscar(a.id)->titulo : "";
        bib_->eliminar(a.id);
        vistaBib_.avisar(Tm(u8"Se quitó " + t + " de la biblioteca."), ImGui::GetTime());
      }
      break;
    }
    case Modo::Pausa: {
      AccionPausa a = dibujarPausa(juego_.titulo, espacio_, ocupado_, tema_);
      if (a == AccionPausa::Continuar) modo_ = Modo::Jugando;
      else if (a == AccionPausa::Guardar) {
        tema_.sonar(emu_->guardarEstado(bib_->rutaEstado(juego_, espacio_)) ? "agregado" : "error");
        actualizarEspacios();
        modo_ = Modo::Jugando;
        modoAnterior_ = modo_;  // que el sonido de "guardado" no lo tape el de volver
      } else if (a == AccionPausa::Cargar) {
        if (emu_->cargarEstado(bib_->rutaEstado(juego_, espacio_))) modo_ = Modo::Jugando;
      } else if (a == AccionPausa::Reiniciar) {
        emu_->reiniciar();
        modo_ = Modo::Jugando;
      } else if (a == AccionPausa::Salir) {
        salirDelJuego();
      }
      if (modo_ == Modo::Jugando && audio_) SDL_ClearAudioStream(audio_);
      break;
    }
    case Modo::Ajustes: {
      int volumenAntes = ajustes_.volumen;
      bool pcAntes = ajustes_.pantallaCompleta;
      bool cerrar = dibujarAjustes(ajustes_, vistaAjustes_, tema_);
      if (vistaAjustes_.pedirImportar) {
        vistaAjustes_.pedirImportar = false;
        abrirDialogoImportar();
      }
      if (volumenAntes != ajustes_.volumen) aplicarVolumen();
      if (ajustes_.sonidos != sonidosAplicados_) {
        aplicarPersonalizacion();
        tema_.sonar("elegir");  // para escuchar cómo suena el paquete nuevo
      }
      if (ajustes_.colorMarcos != tema_.colorMarcos() || ajustes_.colorMenus != tema_.colorMenus())
        aplicarPersonalizacion();
      if (vistaAjustes_.pedirMisSonidos) {
        vistaAjustes_.pedirMisSonidos = false;
        abrirCarpetaMisSonidos();
      }
      if (ajustes_.idioma != codigoDeIdioma(idiomaActual())) fijarIdioma(idiomaDeCodigo(ajustes_.idioma));
      tema_.fijarMovimiento(ajustes_.fondoEnMovimiento);
      vistaBib_.fondoEnMovimiento = ajustes_.fondoEnMovimiento;
      if (pcAntes != ajustes_.pantallaCompleta) aplicarPantallaCompleta();
      if (cerrar) {
        guardarAjustes(datos_, ajustes_);
        modo_ = Modo::Biblioteca;
      }
      break;
    }
    case Modo::Jugando:
      if (trans_ == Transicion::Entrar) {  // la biblioteca se ve debajo mientras el juego sube
        InfoMusica info;
        info.canciones = musica_->canciones();
        info.actual = cancionActual_;
        info.repetir = ajustes_.musicaRepetir;
        dibujarBiblioteca(*bib_, vistaBib_, tema_, info);
      }
      break;
  }

#ifdef __ANDROID__
  tactil_ = controles_.empty();  // con un control conectado, los botones táctiles se esconden
#else
  tactil_ = SDL_getenv_unsafe("BIGNEMU_TACTIL") != nullptr;  // pantallas táctiles de PC y pruebas
#endif
  if (tactil_ && modo_ == Modo::Jugando && trans_ == Transicion::Ninguna) {
    const ImVec2 t = io.DisplaySize;
    dibujarCapaTactil(distribucionTactil(juego_.consola, t.x, t.y, tema_.escalaDpi()), apretadosTactil_,
                      posPausaTactil(), radioPausaTactil(), tema_);
  }
  dibujarAviso(vistaBib_, tema_);
  dibujarAvisoControl(avisoControl_, tema_);
  ImGui::Render();
  SDL_SetRenderScale(render_, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
  ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), render_);
  SDL_SetRenderScale(render_, 1, 1);

  if (trans_ != Transicion::Ninguna) {
    int w, h;
    SDL_GetRenderOutputSize(render_, &w, &h);
    double visible = trans_ == Transicion::Entrar ? avance : 1.0 - avance;  // 1 = juego en pantalla
    SDL_SetRenderDrawBlendMode(render_, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(render_, 0, 0, 0, (Uint8)(160 * visible));  // oscurece la biblioteca
    SDL_FRect todo{0, 0, (float)w, (float)h};
    SDL_RenderFillRect(render_, &todo);
    dibujarPanelJuego((float)((1.0 - visible) * h));
  }
}

void App::aplicarPersonalizacion() {
  if (ajustes_.sonidos != sonidosAplicados_) {
    tema_.elegirSonidos(ajustes_.sonidos, datos_ / "Sonidos");
    sonidosAplicados_ = ajustes_.sonidos;
  }
  tema_.fijarColoresPropios(ajustes_.colorMarcos, ajustes_.colorMenus);
  aplicarTema(tema_);
}

void App::abrirCarpetaMisSonidos() {
  fs::path carpeta = datos_ / "Sonidos";
  std::error_code ec;
  fs::create_directories(carpeta, ec);
  std::string ruta = fs::absolute(carpeta, ec).generic_u8string(), url = "file://";
  if (!ruta.empty() && ruta[0] != '/') url += '/';  // Windows: file:///C:/...
  for (char ch : ruta) {
    if (ch == ' ') url += "%20";
    else url += ch;
  }
  SDL_OpenURL(url.c_str());
}

// Efectos de sonido al pasar de una pantalla a otra.
void App::sonidoDeTransicion() {
  if (modo_ == modoAnterior_) return;
  if (modo_ == Modo::Pausa || modo_ == Modo::Ajustes) tema_.sonar("pausa");
  else if (modo_ == Modo::Biblioteca || (modo_ == Modo::Jugando && modoAnterior_ == Modo::Pausa)) tema_.sonar("volver");
  modoAnterior_ = modo_;
}

bool App::capturar() {
  SDL_Surface* s = SDL_RenderReadPixels(render_, nullptr);
  if (!s) return false;
  bool ok = SDL_SaveBMP(s, op_.salidaCaptura.u8string().c_str());
  SDL_DestroySurface(s);
  return ok;
}

int App::ejecutar() {
  if (!iniciar()) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kNombre, SDL_GetError(), nullptr);
    return 1;
  }
  uint64_t antes = SDL_GetTicksNS();
  while (corriendo_) {
    procesarEventos();
    uint64_t ahora = SDL_GetTicksNS();
    double dt = (ahora - antes) / 1e9;
    antes = ahora;
    if (!op_.captura.empty()) dt = 1.0 / 60.0;  // capturas deterministas
    reloj_ += dt;
    avanzarJuego(dt);
    actualizarMusica();
    dibujar();
    sonidoDeTransicion();
    if (!op_.captura.empty() && ++cuadrosCaptura_ >= 40) {
      bool ok = capturar();
      SDL_RenderPresent(render_);
      return ok ? 0 : 2;
    }
    SDL_RenderPresent(render_);
  }
  return 0;
}

}  // namespace

int ejecutarApp(int argc, char** argv) {
  App app(leerOpciones(argc, argv));
  return app.ejecutar();
}
