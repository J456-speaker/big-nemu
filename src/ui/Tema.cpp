#include "ui/Tema.h"

#include <algorithm>
#include <cmath>
#include <fstream>

#include "stb_image.h"  // la implementación está en core/Imagen.cpp

namespace fs = std::filesystem;

namespace {
const char* kImagenes[] = {"logo",        "tarjeta",    "tarjeta-seleccionada",
                           "consola-gba", "consola-gbc", "consola-gb", "consola-nes", "consola-snes", "consola-n64", "pausa",
                           "icono", "control-xbox",
                           "control-playstation", "control-nintendo"};
const char* kSonidos[] = {"mover", "elegir", "pausa", "volver", "agregado", "error"};

bool leerBytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), {});
  return !out.empty();
}

SDL_Texture* cargarPng(SDL_Renderer* r, const fs::path& p, bool pixelado) {
  std::vector<uint8_t> bytes;
  if (!leerBytes(p, bytes)) return nullptr;
  int w, h, n;
  unsigned char* px = stbi_load_from_memory(bytes.data(), (int)bytes.size(), &w, &h, &n, 4);
  if (!px) return nullptr;
  SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
  if (t) {
    SDL_UpdateTexture(t, nullptr, px, w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(t, pixelado ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
  }
  stbi_image_free(px);
  return t;
}
}  // namespace

ImU32 colorIm(uint32_t c) { return IM_COL32(c >> 24, (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); }
ImVec4 colorVec(uint32_t c) {
  return ImVec4((c >> 24) / 255.f, ((c >> 16) & 0xFF) / 255.f, ((c >> 8) & 0xFF) / 255.f, (c & 0xFF) / 255.f);
}
ImTextureRef refTextura(SDL_Texture* t) { return ImTextureRef((ImTextureID)(intptr_t)t); }

void dibujarCubriendo(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte) {
  float tw, th;
  SDL_GetTextureSize(t, &tw, &th);
  float rw = b.x - a.x, rh = b.y - a.y;
  float s = std::max(rw / tw, rh / th);
  float uw = rw / (tw * s), uh = rh / (th * s);
  ImVec2 uv0((1 - uw) / 2, (1 - uh) / 2), uv1(1 - uv0.x, 1 - uv0.y);
  dl->AddImage(refTextura(t), a, b, uv0, uv1, tinte);
}

void dibujarNueveCortes(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, float borde, float destino) {
  float tw, th;
  SDL_GetTextureSize(t, &tw, &th);
  borde = std::min(borde, std::min(tw, th) / 2);
  destino = std::min(destino, std::min(b.x - a.x, b.y - a.y) / 2);
  float xs[4] = {a.x, a.x + destino, b.x - destino, b.x};
  float ys[4] = {a.y, a.y + destino, b.y - destino, b.y};
  float us[4] = {0, borde / tw, 1 - borde / tw, 1};
  float vs[4] = {0, borde / th, 1 - borde / th, 1};
  for (int j = 0; j < 3; ++j)
    for (int i = 0; i < 3; ++i)
      dl->AddImage(refTextura(t), ImVec2(xs[i], ys[j]), ImVec2(xs[i + 1], ys[j + 1]), ImVec2(us[i], vs[j]),
                   ImVec2(us[i + 1], vs[j + 1]));
}

void rectContenido(SDL_Texture* t, ImVec2 a, ImVec2 b, ImVec2& ca, ImVec2& cb) {
  float tw, th;
  SDL_GetTextureSize(t, &tw, &th);
  float s = std::min((b.x - a.x) / tw, (b.y - a.y) / th);
  ImVec2 c((a.x + b.x) / 2, (a.y + b.y) / 2);
  ca = ImVec2(c.x - tw * s / 2, c.y - th * s / 2);
  cb = ImVec2(c.x + tw * s / 2, c.y + th * s / 2);
}

void dibujarContenido(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte) {
  ImVec2 ca, cb;
  rectContenido(t, a, b, ca, cb);
  dl->AddImage(refTextura(t), ca, cb, ImVec2(0, 0), ImVec2(1, 1), tinte);
}

Tema::~Tema() { liberar(); }

void Tema::liberar() {
  for (auto& [n, t] : imagenes_) SDL_DestroyTexture(t);
  imagenes_.clear();
  for (auto& [r, tx] : portadas_)
    if (tx) SDL_DestroyTexture(tx);
  portadas_.clear();
  liberarFondo();
  lista_.clear();
  if (streamSonido_) SDL_DestroyAudioStream(streamSonido_);
  streamSonido_ = nullptr;
}

void Tema::cargar(SDL_Renderer* renderer, const fs::path& carpeta, float escalaDpi, const fs::path& propios) {
  dpi_ = escalaDpi;
  renderer_ = renderer;
  carpetaTema_ = carpeta;
  carpetaPropios_ = propios;
  config_ = leerConfigTema(carpeta / "tema.json");
  for (const char* n : kImagenes) {
    if (SDL_Texture* t = cargarPng(renderer, carpeta / (std::string(n) + ".png"), config_.pixelado))
      imagenes_[n] = t;
  }
  recargarFondos();
  sonidos_.clear();
  paquete_.clear();
  cargarSonidos(carpeta, false);

  // Fuente: la del tema, si no Segoe UI (Windows) o DejaVu (Linux), si no la de ImGui.
  ImGuiIO& io = ImGui::GetIO();
  io.Fonts->Clear();
  std::vector<fs::path> candidatas = {carpeta / "fuente.ttf", "C:\\Windows\\Fonts\\segoeui.ttf",
                                      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                                      "/System/Library/Fonts/Supplemental/Arial.ttf"};
  ImFont* f = nullptr;
  for (const auto& c : candidatas) {
    std::error_code ec;
    if (fs::exists(c, ec)) {
      f = io.Fonts->AddFontFromFileTTF(c.u8string().c_str(), (float)config_.tamFuente * dpi_);
      if (f) break;
    }
  }
  if (!f) {
    ImFontConfig cfg;
    cfg.SizePixels = (float)config_.tamFuente * dpi_;
    io.Fonts->AddFontDefault(&cfg);
  }
}

SDL_Texture* Tema::imagen(const std::string& nombre) const {
  if (nombre == "fondo") {
    if (cuadros_.empty()) return nullptr;
    if (cuadros_.size() == 1 || msTotal_ <= 0) return cuadros_[0];
    int t = (int)(SDL_GetTicks() % (Uint64)msTotal_);
    for (size_t i = 0; i < cuadros_.size(); ++i) {
      if (t < msCuadros_[i]) return cuadros_[i];
      t -= msCuadros_[i];
    }
    return cuadros_.back();
  }
  auto it = imagenes_.find(nombre);
  return it == imagenes_.end() ? nullptr : it->second;
}

void Tema::liberarFondo() {
  for (SDL_Texture* tx : cuadros_) SDL_DestroyTexture(tx);
  cuadros_.clear();
  msCuadros_.clear();
  msTotal_ = 0;
}

void Tema::recargarFondos() {
  std::string antes = nombreFondo();
  lista_ = listarTodosLosFondos(carpetaTema_, carpetaPropios_);
  elegirFondo(antes);
}

void Tema::elegirFondo(const std::string& nombre) {
  fondoActual_ = 0;
  for (size_t i = 0; i < lista_.size(); ++i)
    if (lista_[i].ruta.stem().u8string() == nombre) fondoActual_ = i;
  cargarFondoActual();
}

void Tema::cargarFondoActual() {
  liberarFondo();
  if (lista_.empty() || !renderer_) return;
  const fs::path& ruta = lista_[fondoActual_].ruta;
  std::vector<uint8_t> bytes;
  int w = 0, h = 0;
  std::vector<CuadroGif> gif;
  if (leerBytes(ruta, bytes) && decodificarGif(bytes, w, h, gif) && gif.size() > 1) {
    // Límite de memoria para GIF muy largos o grandes: se salta cuadros y se suma su duración.
    const size_t kMaxBytes = 256u * 1024 * 1024;
    size_t porCuadro = (size_t)w * h * 4;
    size_t paso = std::max<size_t>(1, (gif.size() * porCuadro + kMaxBytes - 1) / kMaxBytes);
    for (size_t i = 0; i < gif.size(); i += paso) {
      int ms = 0;
      for (size_t k = i; k < std::min(gif.size(), i + paso); ++k) ms += gif[k].ms;
      SDL_Texture* tx = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
      if (!tx) break;
      SDL_UpdateTexture(tx, nullptr, gif[i].rgba.data(), w * 4);
      SDL_SetTextureScaleMode(tx, config_.pixelado ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
      cuadros_.push_back(tx);
      msCuadros_.push_back(ms);
      msTotal_ += ms;
    }
    if (!cuadros_.empty()) return;
  }
  if (SDL_Texture* tx = cargarPng(renderer_, ruta, config_.pixelado)) {  // PNG, JPG o GIF de un cuadro
    cuadros_.push_back(tx);
    msCuadros_.push_back(0);
  }
}

bool Tema::fondoEsPropio(const std::string& nombre) const {
  for (const auto& f : lista_)
    if (f.ruta.stem().u8string() == nombre) return f.propio;
  return false;
}

void Tema::dibujarFondo(ImDrawList* dl, ImVec2 a, ImVec2 b) const {
  SDL_Texture* tx = imagen("fondo");
  double s = SDL_GetTicks() / 1000.0;
  if (!tx) {
    dl->AddRectFilledMultiColor(a, b, IM_COL32(28, 24, 40, 255), IM_COL32(28, 24, 40, 255),
                                IM_COL32(14, 12, 20, 255), IM_COL32(14, 12, 20, 255));
  } else if (!movimiento_) {
    dibujarCubriendo(dl, tx, a, b);
  } else {
    // Acercamiento y desplazamiento lentos (efecto "Ken Burns")
    float tw, th;
    SDL_GetTextureSize(tx, &tw, &th);
    float rw = b.x - a.x, rh = b.y - a.y;
    float esc = std::max(rw / tw, rh / th);
    float uw = rw / (tw * esc), uh = rh / (th * esc);  // parte visible sin movimiento
    float zoom = 1.08f + 0.03f * (float)std::sin(s * 0.07);
    uw /= zoom;
    uh /= zoom;
    float cx = 0.5f + (float)std::sin(s * 0.05) * (1 - uw) * 0.45f;
    float cy = 0.5f + (float)std::cos(s * 0.04) * (1 - uh) * 0.45f;
    dl->AddImage(refTextura(tx), a, b, ImVec2(cx - uw / 2, cy - uh / 2), ImVec2(cx + uw / 2, cy + uh / 2));
  }
  if (!movimiento_) return;
  // Partículas de luz cuadradas que suben despacio y titilan
  ImU32 acento = colorIm(config_.colores.acento);
  float tam = 3.0f * dpi_;
  for (int i = 0; i < 42; ++i) {
    auto azar = [&](float k) {
      float v = std::sin(i * 12.9898f + k * 78.233f) * 43758.5453f;
      return v - std::floor(v);
    };
    float x = a.x + azar(1) * (b.x - a.x) + (float)std::sin(s * 0.6 + i) * 6 * dpi_;
    float vel = 0.012f + azar(2) * 0.03f;
    float y01 = azar(3) - (float)(s * vel);
    y01 -= std::floor(y01);
    float y = a.y + y01 * (b.y - a.y);
    int alfa = (int)(60 + 140 * (0.5 + 0.5 * std::sin(s * (1.2 + azar(4) * 2) + i)));
    float t = tam * (1 + (i % 3));
    ImU32 col = (i % 4 == 0) ? ((acento & 0x00FFFFFF) | ((ImU32)alfa << 24)) : IM_COL32(255, 245, 255, alfa);
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + t, y + t), col);
  }
}

SDL_Texture* Tema::portada(const fs::path& ruta) {
  if (ruta.empty() || !renderer_) return nullptr;
  std::string k = ruta.u8string();
  auto it = portadas_.find(k);
  if (it != portadas_.end()) return it->second;
  SDL_Texture* tx = cargarPng(renderer_, ruta, false);  // stb_image también lee JPG
  portadas_[k] = tx;
  return tx;
}

void Tema::olvidarPortada(const fs::path& ruta) {
  auto it = portadas_.find(ruta.u8string());
  if (it == portadas_.end()) return;
  if (it->second) SDL_DestroyTexture(it->second);
  portadas_.erase(it);
}

std::vector<std::string> Tema::nombresFondos() const {
  std::vector<std::string> n;
  for (const auto& f : lista_) n.push_back(f.ruta.stem().u8string());
  return n;
}

std::string Tema::nombreFondo() const {
  return lista_.empty() ? "" : lista_[fondoActual_].ruta.stem().u8string();
}

void Tema::cargarSonidos(const fs::path& carpeta, bool soloFaltantes) {
  for (const char* n : kSonidos) {
    if (soloFaltantes && sonidos_.count(n)) continue;
    Sonido s;
    Uint8* buf = nullptr;
    Uint32 len = 0;
    std::string ruta = (carpeta / (std::string(n) + ".wav")).u8string();
    if (SDL_LoadWAV(ruta.c_str(), &s.spec, &buf, &len)) {
      s.datos.assign(buf, buf + len);
      SDL_free(buf);
      sonidos_[n] = std::move(s);
    }
  }
}

std::vector<std::string> Tema::paquetesSonido() const {
  std::vector<std::string> v{""};  // Clásico
  std::error_code ec;
  std::vector<std::string> carpetas;
  for (const auto& e : fs::directory_iterator(carpetaTema_ / "Sonidos", ec))
    if (e.is_directory(ec)) carpetas.push_back(e.path().filename().u8string());
  std::sort(carpetas.begin(), carpetas.end());
  v.insert(v.end(), carpetas.begin(), carpetas.end());
  v.push_back(kMisSonidos);
  return v;
}

void Tema::elegirSonidos(const std::string& paquete, const fs::path& carpetaMios) {
  sonidos_.clear();
  paquete_ = paquete;
  if (paquete == kMisSonidos) cargarSonidos(carpetaMios, false);
  else if (!paquete.empty()) cargarSonidos(carpetaTema_ / "Sonidos" / fs::u8path(paquete), false);
  cargarSonidos(carpetaTema_, true);  // lo que falte, del Clásico
  if (paquete != kMisSonidos && !paquete.empty() && sonidos_.empty()) paquete_.clear();
}

void Tema::sonar(const std::string& nombre) {
  auto it = sonidos_.find(nombre);
  if (it == sonidos_.end() || volumen_ <= 0) return;
  const Sonido& s = it->second;
  if (!streamSonido_ || specStream_.format != s.spec.format || specStream_.channels != s.spec.channels ||
      specStream_.freq != s.spec.freq) {
    if (streamSonido_) SDL_DestroyAudioStream(streamSonido_);
    streamSonido_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &s.spec, nullptr, nullptr);
    specStream_ = s.spec;
    if (!streamSonido_) return;
    SDL_ResumeAudioStreamDevice(streamSonido_);
  }
  SDL_ClearAudioStream(streamSonido_);
  SDL_SetAudioStreamGain(streamSonido_, volumen_);
  SDL_PutAudioStreamData(streamSonido_, s.datos.data(), (int)s.datos.size());
}

void aplicarTema(const Tema& tema) {
  const ColoresTema& c = tema.config().colores;
  ImGuiStyle& st = ImGui::GetStyle();
  st = ImGuiStyle();
  ImGui::StyleColorsDark(&st);
  st.WindowRounding = 14;
  st.FrameRounding = 10;
  st.PopupRounding = 10;
  st.GrabRounding = 8;
  st.TabRounding = 8;
  st.ChildRounding = 12;
  st.WindowBorderSize = 0;
  st.FrameBorderSize = 0;
  st.FramePadding = ImVec2(14, 8);
  st.ItemSpacing = ImVec2(10, 10);
  st.WindowPadding = ImVec2(20, 20);
  st.ScrollbarSize = 12;
  st.ScaleAllSizes(tema.escalaDpi());

  ImVec4* col = st.Colors;
  ImVec4 acento = colorVec(c.acento);
  ImVec4 acentoSuave = acento;
  acentoSuave.w = 0.35f;
  col[ImGuiCol_Text] = colorVec(c.texto);
  col[ImGuiCol_TextDisabled] = colorVec(c.textoSecundario);
  col[ImGuiCol_WindowBg] = colorVec(c.panel);
  col[ImGuiCol_PopupBg] = colorVec(c.panel);
  col[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
  col[ImGuiCol_Button] = colorVec(c.boton);
  col[ImGuiCol_ButtonHovered] = colorVec(c.botonEncima);
  col[ImGuiCol_ButtonActive] = acento;
  col[ImGuiCol_FrameBg] = colorVec(c.boton);
  col[ImGuiCol_FrameBgHovered] = colorVec(c.botonEncima);
  col[ImGuiCol_FrameBgActive] = colorVec(c.botonEncima);
  col[ImGuiCol_Header] = colorVec(c.boton);
  col[ImGuiCol_HeaderHovered] = colorVec(c.botonEncima);
  col[ImGuiCol_HeaderActive] = acento;
  col[ImGuiCol_Tab] = colorVec(c.boton);
  col[ImGuiCol_TabHovered] = colorVec(c.botonEncima);
  col[ImGuiCol_TabSelected] = acento;
  col[ImGuiCol_SliderGrab] = acento;
  col[ImGuiCol_SliderGrabActive] = acento;
  col[ImGuiCol_CheckMark] = acento;
  col[ImGuiCol_NavCursor] = acento;
  col[ImGuiCol_DragDropTarget] = acento;  // marco al soltar un juego sobre una carpeta
  col[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.55f);
  col[ImGuiCol_TextSelectedBg] = acentoSuave;
  if (uint32_t m = tema.colorMenus()) {  // color propio de los mini menús
    ImVec4 v = colorVec(m);
    v.w = 0.96f;
    col[ImGuiCol_PopupBg] = v;
    col[ImGuiCol_Border] = ImVec4(std::min(1.f, v.x * 1.6f + 0.15f), std::min(1.f, v.y * 1.6f + 0.15f),
                                  std::min(1.f, v.z * 1.6f + 0.15f), 0.6f);
    st.PopupBorderSize = 1;
  }
}
