#include "ui/Tema.h"

#include <algorithm>
#include <fstream>

#include "stb_image.h"  // la implementación está en core/Imagen.cpp

namespace fs = std::filesystem;

namespace {
const char* kImagenes[] = {"logo",        "tarjeta",    "tarjeta-seleccionada",
                           "consola-gba", "consola-gbc", "consola-gb", "pausa",
                           "icono"};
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

void dibujarContenido(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte) {
  float tw, th;
  SDL_GetTextureSize(t, &tw, &th);
  float rw = b.x - a.x, rh = b.y - a.y;
  float s = std::min(rw / tw, rh / th);
  ImVec2 c((a.x + b.x) / 2, (a.y + b.y) / 2);
  ImVec2 m(tw * s / 2, th * s / 2);
  dl->AddImage(refTextura(t), ImVec2(c.x - m.x, c.y - m.y), ImVec2(c.x + m.x, c.y + m.y), ImVec2(0, 0),
               ImVec2(1, 1), tinte);
}

Tema::~Tema() { liberar(); }

void Tema::liberar() {
  for (auto& [n, t] : imagenes_) SDL_DestroyTexture(t);
  imagenes_.clear();
  for (auto& [r, tx] : portadas_)
    if (tx) SDL_DestroyTexture(tx);
  portadas_.clear();
  for (SDL_Texture* tx : fondos_) SDL_DestroyTexture(tx);
  fondos_.clear();
  rutasFondos_.clear();
  if (streamSonido_) SDL_DestroyAudioStream(streamSonido_);
  streamSonido_ = nullptr;
}

void Tema::cargar(SDL_Renderer* renderer, const fs::path& carpeta, float escalaDpi) {
  dpi_ = escalaDpi;
  renderer_ = renderer;
  config_ = leerConfigTema(carpeta / "tema.json");
  for (const char* n : kImagenes) {
    if (SDL_Texture* t = cargarPng(renderer, carpeta / (std::string(n) + ".png"), config_.pixelado))
      imagenes_[n] = t;
  }
  for (const auto& r : listarFondos(carpeta)) {
    if (SDL_Texture* tx = cargarPng(renderer, r, config_.pixelado)) {
      rutasFondos_.push_back(r);
      fondos_.push_back(tx);
    }
  }
  for (const char* n : kSonidos) {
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
  if (nombre == "fondo") return fondos_.empty() ? nullptr : fondos_[fondoActual_];
  auto it = imagenes_.find(nombre);
  return it == imagenes_.end() ? nullptr : it->second;
}

void Tema::elegirFondo(const std::string& nombre) { fondoActual_ = indiceFondo(rutasFondos_, nombre); }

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
  for (const auto& r : rutasFondos_) n.push_back(r.stem().u8string());
  return n;
}

std::string Tema::nombreFondo() const {
  return rutasFondos_.empty() ? "" : rutasFondos_[fondoActual_].stem().u8string();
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
  col[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.55f);
  col[ImGuiCol_TextSelectedBg] = acentoSuave;
}
