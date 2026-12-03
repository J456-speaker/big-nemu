#include <algorithm>
#include <cstdio>
#include <utility>
#include <cmath>

#include "ui/Avatar.h"
#include "ui/BotonAnimado.h"
#include "ui/Vistas.h"

namespace {

constexpr float kTarjetaAncho = 180.f;
constexpr float kTarjetaAlto = 200.f;

uint32_t colorConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return 0x6A4FC8FF;
    case Consola::GBC: return 0x1FA39AFF;
    case Consola::NES: return 0xC8404FFF;
    case Consola::SNES: return 0x7E64D6FF;
    case Consola::N64: return 0x2F78D0FF;
    default: return 0x7E9A3AFF;
  }
}
const char* siglaConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "GBA";
    case Consola::GBC: return "GBC";
    case Consola::NES: return "NES";
    case Consola::SNES: return "SNES";
    case Consola::N64: return "N64";
    default: return "GB";
  }
}
const char* imagenConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "consola-gba";
    case Consola::GBC: return "consola-gbc";
    case Consola::NES: return "consola-nes";
    case Consola::SNES: return "consola-snes";
    case Consola::N64: return "consola-n64";
    default: return "consola-gb";
  }
}

// Texto centrado, cortado a lo ancho y a un máximo de líneas.
void textoEnCaja(ImDrawList* dl, const char* t, ImVec2 a, float ancho, int maxLineas, ImU32 col, float tam) {
  ImFont* f = ImGui::GetFont();
  float altoLinea = tam * 1.15f;
  const char* p = t;
  const char* fin = t + strlen(t);
  for (int linea = 0; linea < maxLineas && p < fin; ++linea) {
    const char* corte = f->CalcWordWrapPosition(tam, p, fin, ancho);
    if (corte == p) corte = p + 1;
    std::string s(p, corte);
    bool ultima = linea == maxLineas - 1 && corte < fin;
    if (ultima) {
      while (!s.empty() && f->CalcTextSizeA(tam, FLT_MAX, 0, (s + "...").c_str()).x > ancho) s.pop_back();
      s += "...";
    }
    while (!s.empty() && s.back() == ' ') s.pop_back();
    float w = f->CalcTextSizeA(tam, FLT_MAX, 0, s.c_str()).x;
    dl->AddText(f, tam, ImVec2(a.x + (ancho - w) / 2, a.y + linea * altoLinea), col, s.c_str());
    p = corte;
    while (p < fin && *p == ' ') ++p;
  }
}

// Color propio de los marcos: el borde con ese color y el cuerpo oscurecido.
ImU32 tonoMarco(uint32_t rgba, float luz, float alfa = 1.f) {
  float r = ((rgba >> 24) & 0xFF) * luz, g = ((rgba >> 16) & 0xFF) * luz, b = ((rgba >> 8) & 0xFF) * luz;
  return IM_COL32((int)std::min(255.f, r), (int)std::min(255.f, g), (int)std::min(255.f, b), (int)(alfa * 255));
}

void dibujarTarjeta(ImDrawList* dl, const Juego& j, ImVec2 a, ImVec2 b, bool seleccionada, Tema& tema, float dpi,
                    SDL_Texture* portada, float sello) {
  const ColoresTema& c = tema.config().colores;
  SDL_Texture* marco = tema.imagen(seleccionada ? "tarjeta-seleccionada" : "tarjeta");
  if (!marco && seleccionada) marco = tema.imagen("tarjeta");
  float r = 14 * dpi;
  if (uint32_t m = tema.colorMarcos()) {
    dl->AddRectFilled(a, b, tonoMarco(m, seleccionada ? 0.32f : 0.2f, 0.94f), r);
    if (seleccionada) dl->AddRect(a, b, tonoMarco(m, 1.0f, 0.35f), r + 3 * dpi, 0, 8 * dpi);  // brillo
    dl->AddRect(a, b, tonoMarco(m, seleccionada ? 1.25f : 0.85f), r, 0, (seleccionada ? 3.f : 1.5f) * dpi);
  } else if (marco) {
    dibujarCubriendo(dl, marco, a, b);
  } else {
    dl->AddRectFilled(a, b, colorIm(seleccionada ? c.botonEncima : c.boton), r);
  }
  if (seleccionada && !tema.colorMarcos() && !tema.imagen("tarjeta-seleccionada"))
    dl->AddRect(a, b, colorIm(c.acento), r, 0, 3 * dpi);

  float pad = 12 * dpi;
  ImVec2 ia(a.x + pad, a.y + pad), ib(b.x - pad, a.y + (b.y - a.y) * 0.62f);
  if (portada) {
    dibujarContenido(dl, portada, ia, ib);
    // Con portada propia, la sigla de la consola aparece chiquita en una esquina al pasar el cursor.
    SDL_Texture* icono = tema.imagen(imagenConsola(j.consola));
    if (sello > 0.01f && icono) {
      ImVec2 ca, cb;
      rectContenido(portada, ia, ib, ca, cb);
      float alto = 26 * dpi, m = 6 * dpi, sube = 4 * dpi * (1 - sello);
      float tw, th;
      SDL_GetTextureSize(icono, &tw, &th);
      ImVec2 sa(ca.x + m, cb.y - m - alto + sube);
      ImVec2 sb(sa.x + alto * tw / th, sa.y + alto);
      dl->AddRectFilled(ImVec2(sa.x + 1, sa.y + 2), ImVec2(sb.x + 1, sb.y + 2), IM_COL32(0, 0, 0, (int)(90 * sello)),
                        5 * dpi);
      dibujarContenido(dl, icono, sa, sb, IM_COL32(255, 255, 255, (int)(255 * sello)));
    }
  } else if (SDL_Texture* icono = tema.imagen(imagenConsola(j.consola))) {
    dibujarContenido(dl, icono, ia, ib);
  } else {
    dl->AddRectFilled(ia, ib, colorIm(colorConsola(j.consola)), r * 0.7f);
    float tam = 40 * dpi;
    const char* sigla = siglaConsola(j.consola);
    ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(tam, FLT_MAX, 0, sigla);
    dl->AddText(ImGui::GetFont(), tam, ImVec2((ia.x + ib.x - ts.x) / 2, (ia.y + ib.y - ts.y) / 2),
                IM_COL32(255, 255, 255, 235), sigla);
  }
  float tamTexto = ImGui::GetFontSize();
  float anchoTexto = (b.x - a.x) - 2 * pad;
  textoEnCaja(dl, j.titulo.c_str(), ImVec2(a.x + pad, ib.y + 8 * dpi), anchoTexto, 2, colorIm(c.texto), tamTexto);
  textoEnCaja(dl, nombreConsola(j.consola), ImVec2(a.x + pad, b.y - pad - tamTexto * 0.85f), anchoTexto, 1,
              colorIm(c.textoSecundario), tamTexto * 0.8f);
}

}  // namespace

namespace {
void menuMusica(InfoMusica& m, AccionBiblioteca& accion, const ColoresTema& c, float dpi) {
  ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
  ImGui::TextUnformatted(T("Música"));
  ImGui::PopFont();
  ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
  if (m.canciones.empty()) {
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 320 * dpi);
    ImGui::TextUnformatted(T("Agrega tus canciones .mp3 para escucharlas mientras eliges juego. "
                             "También puedes arrastrarlas a la ventana."));
    ImGui::PopTextWrapPos();
  } else {
    ImGui::Text("%s %s", m.sonando ? T("Sonando:") : T("En pausa:"), m.actual.c_str());
  }
  ImGui::PopStyleColor();
  ImGui::Spacing();
  float ancho = 320 * dpi;
  if (!m.canciones.empty()) {
    float b = (ancho - ImGui::GetStyle().ItemSpacing.x) / 2;
    ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
    if (BotonAnimado(m.sonando ? T("Pausar") : T("Reproducir"), ImVec2(b, 0))) accion.tipo = AccionBiblioteca::MusicaPausar;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (BotonAnimado(T("Siguiente"), ImVec2(b, 0))) accion.tipo = AccionBiblioteca::MusicaSiguiente;
    // Alterna entre repetir la canción y pasar a la siguiente al terminar
    if (BotonAnimado(m.repetir ? T("Modo: repetir canción") : T("Modo: lista de reproducción"), ImVec2(ancho, 0)))
      accion.tipo = AccionBiblioteca::MusicaModo;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Toca para cambiar de modo"));
    ImGui::SetNextItemWidth(ancho);
    if (ImGui::SliderInt("##volmus", &m.volumen, 0, 100, T("Volumen %d%%"))) accion.tipo = AccionBiblioteca::MusicaVolumen;
    ImGui::Spacing();
    ImGui::BeginChild("##canciones", ImVec2(ancho, std::min(260 * dpi, m.canciones.size() * ImGui::GetTextLineHeightWithSpacing() + 8 * dpi)));
    for (const auto& s : m.canciones) {
      ImGui::PushID(s.c_str());
      float quitar = ImGui::CalcTextSize(T("Quitar")).x + ImGui::GetStyle().FramePadding.x * 2;
      if (ImGui::Selectable(s.c_str(), s == m.actual, 0, ImVec2(ancho - quitar - 16 * dpi, 0)))
        accion = {AccionBiblioteca::MusicaElegir, s};
      ImGui::SameLine(ancho - quitar - 8 * dpi);
      if (ImGui::SmallButton(T("Quitar"))) accion = {AccionBiblioteca::MusicaQuitar, s};
      ImGui::PopID();
    }
    ImGui::EndChild();
  }
  if (BotonAnimado(T("Agregar canciones (.mp3)"), ImVec2(ancho, 0))) accion.tipo = AccionBiblioteca::AgregarMusica;
}
}  // namespace

// Carpeta como en una PC o la 3DS: pestaña arriba, y adentro hasta 4 miniaturas de sus juegos.
// "nueva" dibuja el recuadro punteado "Nueva carpeta".
void dibujarCarpeta(ImDrawList* dl, ImVec2 a, ImVec2 b, bool nueva, const std::string& nombre,
                    const std::vector<Juego>& dentro, bool sel, const Biblioteca& bib, Tema& tema, float dpi) {
  const ColoresTema& c = tema.config().colores;
  float w = b.x - a.x, h = b.y - a.y, r = 12 * dpi;
  float altoIcono = h * 0.66f;
  ImVec2 ia(a.x + 10 * dpi, a.y + 14 * dpi), ib(b.x - 10 * dpi, a.y + altoIcono);
  if (nueva) {
    ImU32 col = colorIm(sel ? c.acento : c.textoSecundario);
    for (float x = ia.x; x < ib.x; x += 12 * dpi) {  // borde punteado
      dl->AddLine(ImVec2(x, ia.y), ImVec2(std::min(x + 6 * dpi, ib.x), ia.y), col, 2 * dpi);
      dl->AddLine(ImVec2(x, ib.y), ImVec2(std::min(x + 6 * dpi, ib.x), ib.y), col, 2 * dpi);
    }
    for (float y = ia.y; y < ib.y; y += 12 * dpi) {
      dl->AddLine(ImVec2(ia.x, y), ImVec2(ia.x, std::min(y + 6 * dpi, ib.y)), col, 2 * dpi);
      dl->AddLine(ImVec2(ib.x, y), ImVec2(ib.x, std::min(y + 6 * dpi, ib.y)), col, 2 * dpi);
    }
    ImVec2 m((ia.x + ib.x) / 2, (ia.y + ib.y) / 2);
    float l = 16 * dpi;
    dl->AddLine(ImVec2(m.x - l, m.y), ImVec2(m.x + l, m.y), col, 4 * dpi);
    dl->AddLine(ImVec2(m.x, m.y - l), ImVec2(m.x, m.y + l), col, 4 * dpi);
  } else {
    uint32_t mc = tema.colorMarcos();
    ImU32 cuerpo = mc ? tonoMarco(mc, sel ? 0.32f : 0.2f, 0.94f) : colorIm(sel ? c.botonEncima : c.boton);
    ImU32 borde = mc ? tonoMarco(mc, sel ? 1.25f : 0.95f) : colorIm(c.acento);
    // pestaña
    ImVec2 pa(ia.x, ia.y - 9 * dpi), pb(ia.x + w * 0.38f, ia.y + 6 * dpi);
    dl->AddRectFilled(pa, pb, cuerpo, 6 * dpi, ImDrawFlags_RoundCornersTop);
    dl->AddRect(pa, pb, borde, 6 * dpi, ImDrawFlags_RoundCornersTop, (sel ? 3.f : 1.5f) * dpi);
    dl->AddRectFilled(ia, ib, cuerpo, r);
    dl->AddRect(ia, ib, borde, r, 0, (sel ? 3.f : 1.5f) * dpi);
    // miniaturas 2x2
    float m = 8 * dpi, cw = (ib.x - ia.x - 3 * m) / 2, ch = (ib.y - ia.y - 3 * m) / 2;
    for (size_t k = 0; k < dentro.size() && k < 4; ++k) {
      ImVec2 ma(ia.x + m + (k % 2) * (cw + m), ia.y + m + (k / 2) * (ch + m));
      ImVec2 mb(ma.x + cw, ma.y + ch);
      std::filesystem::path pp = bib.rutaPortada(dentro[k]);
      SDL_Texture* img = pp.empty() ? tema.imagen(imagenConsola(dentro[k].consola)) : tema.portada(pp);
      if (img) dibujarContenido(dl, img, ma, mb);
      else dl->AddRectFilled(ma, mb, colorIm(colorConsola(dentro[k].consola)), 4 * dpi);
    }
  }
  // nombre y cantidad
  const char* titulo = nueva ? T("Nueva carpeta") : nombre.c_str();
  std::string cuenta = nueva ? std::string()
                             : (idiomaActual() == Idioma::EN
                                    ? std::to_string(dentro.size()) + (dentro.size() == 1 ? " game" : " games")
                                    : std::to_string(dentro.size()) + (dentro.size() == 1 ? " juego" : " juegos"));
  ImVec2 ts = ImGui::CalcTextSize(titulo);
  float ty = a.y + altoIcono + 10 * dpi;
  dl->PushClipRect(a, b, true);
  dl->AddText(ImVec2(a.x + std::max(6 * dpi, (w - ts.x) / 2), ty), colorIm(c.texto), titulo);
  if (!cuenta.empty()) {
    ImVec2 cs = ImGui::CalcTextSize(cuenta.c_str());
    dl->AddText(ImVec2(a.x + (w - cs.x) / 2, ty + ts.y + 4 * dpi), colorIm(c.textoSecundario), cuenta.c_str());
  }
  dl->PopClipRect();
}

AccionBiblioteca dibujarBiblioteca(const Biblioteca& bib, EstadoVistaBiblioteca& e, Tema& tema, InfoMusica& musica) {
  AccionBiblioteca accion;
  const ColoresTema& c = tema.config().colores;
  float dpi = tema.escalaDpi();
  ImGuiViewport* vp = ImGui::GetMainViewport();

  // Fondo
  ImDrawList* fondo = ImGui::GetBackgroundDrawList();
  ImVec2 va = vp->Pos, vb(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y);
  tema.dibujarFondo(fondo, va, vb);

  // Sombra arriba para que el logo y los botones se lean sobre fondos claros
  fondo->AddRectFilledMultiColor(va, ImVec2(vb.x, va.y + 120 * dpi), IM_COL32(8, 6, 18, 170), IM_COL32(8, 6, 18, 170),
                                 IM_COL32(8, 6, 18, 0), IM_COL32(8, 6, 18, 0));

  ImGui::SetNextWindowPos(vp->Pos);
  ImGui::SetNextWindowSize(vp->Size);
  if (e.enfocarAlAbrir) {
    ImGui::SetNextWindowFocus();
    e.enfocarAlAbrir = false;
    e.enfocarTarjeta = true;
  }
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
  ImGui::Begin("##biblioteca", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                   ImGuiWindowFlags_NoSavedSettings);
  ImGui::PopStyleColor();

  // ---- Barra superior ----
  float altoBarra = 76 * dpi;  // alto como para que se lea el texto del logo
  if (SDL_Texture* logo = tema.imagen("logo")) {
    float tw, th;
    SDL_GetTextureSize(logo, &tw, &th);
    float h = altoBarra, w = tw * h / th;
    ImGui::Image(refTextura(logo), ImVec2(w, h));
  } else {
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.8f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (altoBarra - ImGui::GetFontSize()) / 2);
    ImGui::TextUnformatted(T("Mis juegos"));
    ImGui::PopFont();
  }
  float finLogo = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;

  // Cada botón mide lo que necesite su texto en el idioma actual (con un mínimo)
  auto anchoPara = [&](const char* s, float minimo) {
    return std::max(minimo * dpi, ImGui::CalcTextSize(s).x + ImGui::GetStyle().FramePadding.x * 2 + 8 * dpi);
  };
  float anchoBotones = anchoPara(T("Agregar juegos"), 120);
  float anchoAjustes = anchoPara(T("Ajustes"), 90);
  float anchoFondo = anchoPara(T("Fondo"), 80);
  float anchoMusica = anchoPara(T("Música"), 80);
  float anchoIdioma = 52 * dpi;
  float anchoPerfil = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x;
#ifdef __ANDROID__
  float anchoCerrar = 0;  // en el celular las apps se cierran desde el sistema
#else
  float anchoCerrar = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x;
#endif
  bool hayFondos = true;  // el menú "Fondo" siempre está: también sirve para agregar los tuyos
  float anchoBuscar = 240 * dpi;
  float anchoOrden = 122 * dpi;
  float anchoConsola = std::max(96 * dpi, ImGui::CalcTextSize(T("Todas")).x + 44 * dpi);
  float derecha = ImGui::GetWindowContentRegionMax().x;
  float y = ImGui::GetStyle().WindowPadding.y + (altoBarra - ImGui::GetFrameHeight()) / 2;
  float x = derecha - (anchoBuscar + anchoOrden + anchoConsola + ImGui::GetStyle().ItemSpacing.x + anchoBotones + anchoAjustes + 3 * ImGui::GetStyle().ItemSpacing.x +
                       (hayFondos ? anchoFondo + ImGui::GetStyle().ItemSpacing.x : 0) + anchoMusica +
                       anchoIdioma + 2 * ImGui::GetStyle().ItemSpacing.x + anchoCerrar + anchoPerfil);
  // Las letras "BIG NEMU" van al lado del logo; para que quepan, el buscador puede achicarse
  // hasta 140 px. Si ni así caben (ventana muy angosta), no se muestran.
  SDL_Texture* letras = tema.imagen("letras");
  float letrasW = 0, letrasH = 32 * dpi, separacion = 12 * dpi;
  if (letras) {
    float tw, th;
    SDL_GetTextureSize(letras, &tw, &th);
    letrasW = tw * letrasH / th;
    float conLetras = finLogo + letrasW + 2 * separacion;
    if (x + (anchoBuscar - 140 * dpi) < conLetras) letras = nullptr;
    else finLogo = conLetras - 24 * dpi + separacion;
  }
  float minimo = finLogo + 24 * dpi;
  if (x < minimo) {  // ventana angosta: el buscador cede espacio
    anchoBuscar = std::max(100 * dpi, anchoBuscar - (minimo - x));
    x = minimo;
  }
  if (letras) {
    ImGui::SetCursorPos(ImVec2(finLogo + 24 * dpi - separacion - letrasW - separacion,
                               ImGui::GetStyle().WindowPadding.y + (altoBarra - letrasH) / 2));
    ImGui::Image(refTextura(letras), ImVec2(letrasW, letrasH));
  }
  ImGui::SetCursorPos(ImVec2(x, y));
  ImGui::SetNextItemWidth(anchoBuscar);
  ImGui::InputTextWithHint("##buscar", T("Buscar..."), e.filtro, sizeof e.filtro);
  ImGui::SameLine();
  ImGui::SetNextItemWidth(anchoOrden);
  const char* ordenes[] = {T("Recientes"), "A - Z"};
  int orden = e.orden == Orden::Recientes ? 0 : 1;
  if (ImGui::Combo("##orden", &orden, ordenes, 2)) e.orden = orden == 0 ? Orden::Recientes : Orden::Nombre;
  ImGui::SameLine();
  ImGui::SetNextItemWidth(anchoConsola);
  const char* consolas[] = {T("Todas"), "GB", "GBC", "GBA", "NES", "SNES", "N64"};
  ImGui::Combo("##consola", &e.consola, consolas, 7);
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Mostrar solo una consola"));
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
  if (BotonAnimado(T("Agregar juegos"), ImVec2(anchoBotones, 0))) accion.tipo = AccionBiblioteca::Agregar;
  ImGui::PopStyleColor();
  ImGui::SameLine();
  if (BotonAnimado(T("Música"), ImVec2(anchoMusica, 0))) ImGui::OpenPopup("##musica");
  if (ImGui::BeginPopup("##musica")) {
    menuMusica(musica, accion, c, dpi);
    ImGui::EndPopup();
  }
  ImGui::SameLine();
  if (hayFondos) {
    if (BotonAnimado(T("Fondo"), ImVec2(anchoFondo, 0))) ImGui::OpenPopup("##fondos");
    if (ImGui::BeginPopup("##fondos")) {
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextUnformatted(T("Elige un fondo"));
      ImGui::PopStyleColor();
      ImGui::Separator();
      std::string actual = tema.nombreFondo();
      float anchoLista = 280 * dpi;
      ImGui::BeginChild("##listafondos", ImVec2(anchoLista, std::min(360 * dpi, tema.cantidadFondos() *
                                                                     ImGui::GetTextLineHeightWithSpacing() + 8 * dpi)));
      for (const auto& n : tema.nombresFondos()) {
        ImGui::PushID(n.c_str());
        bool propio = tema.fondoEsPropio(n);
        float quitar = propio ? ImGui::CalcTextSize(T("Quitar")).x + 20 * dpi : 0;
        if (ImGui::Selectable(n.c_str(), n == actual, 0, ImVec2(anchoLista - quitar - 12 * dpi, 0)))
          accion = {AccionBiblioteca::ElegirFondo, n};
        if (n == actual && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
        if (propio) {
          ImGui::SameLine(anchoLista - quitar);
          if (ImGui::SmallButton(T("Quitar"))) accion = {AccionBiblioteca::QuitarFondo, n};
        }
        ImGui::PopID();
      }
      ImGui::EndChild();
      ImGui::Separator();
      bool mov = e.fondoEnMovimiento;
      if (ImGui::Checkbox(T("Fondo en movimiento"), &mov)) accion.tipo = AccionBiblioteca::MovimientoFondo;
      if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Acerca el fondo despacio y agrega partículas de luz. Los GIF animados se mueven siempre."));
      if (BotonAnimado(T("Agregar fondo..."), ImVec2(anchoLista, 0))) accion.tipo = AccionBiblioteca::AgregarFondo;
      ImGui::EndPopup();
    }
    ImGui::SameLine();
  }
  if (BotonAnimado(idiomaActual() == Idioma::ES ? "ES##idioma" : "EN##idioma", ImVec2(anchoIdioma, 0)))
    accion.tipo = AccionBiblioteca::CambiarIdioma;
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Cambiar idioma"));
  ImGui::SameLine();
  // Perfil local: círculo con el avatar, abre su mini menú
  {
    float fh = ImGui::GetFrameHeight();
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool abrir = ImGui::InvisibleButton("##perfil", ImVec2(fh, fh)) || std::exchange(e.abrirPerfil, false);
    bool encima = ImGui::IsItemHovered();
    if (encima)
      ImGui::SetTooltip("%s", e.perfil.creado() ? (std::string(T("Hola, ")) + e.perfil.nombre).c_str()
                                                 : T("Crear mi perfil de Big Nemu"));
    float rad = fh / 2 * (encima ? 1.0f : 0.92f);
    dibujarAvatar(ImGui::GetWindowDrawList(), ImVec2(p.x + fh / 2, p.y + fh / 2), rad,
                  e.perfil.creado() ? e.perfil.avatar : -1, e.perfil.color, e.perfil.nombre);
    if (abrir) {
      e.borradorPerfil = e.perfil;
      if (!e.borradorPerfil.creado()) e.borradorPerfil.color = c.acento;
      std::snprintf(e.nombrePerfil, sizeof(e.nombrePerfil), "%s", e.perfil.nombre.c_str());
      ImGui::OpenPopup("###perfil");
    }
    ImGui::SameLine();
  }
  if (BotonAnimado(T("Ajustes"), ImVec2(anchoAjustes, 0))) accion.tipo = AccionBiblioteca::AbrirAjustes;
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopup("###perfil")) {
    Perfil& b = e.borradorPerfil;
    float ancho = 340 * dpi;
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.25f);
    ImGui::TextUnformatted(e.perfil.creado() ? T("Mi perfil") : T("Crea tu perfil"));
    ImGui::PopFont();
    // vista previa grande
    {
      float rg = 40 * dpi;
      ImVec2 p = ImGui::GetCursorScreenPos();
      ImGui::Dummy(ImVec2(ancho, rg * 2 + 6 * dpi));
      dibujarAvatar(ImGui::GetWindowDrawList(), ImVec2(p.x + ancho / 2, p.y + rg + 3 * dpi), rg, b.avatar, b.color,
                    e.nombrePerfil);
    }
    ImGui::TextUnformatted(T("Nombre"));
    ImGui::SetNextItemWidth(ancho);
    ImGui::InputTextWithHint("##nombrePerfil", T("¿Cómo te llamas?"), e.nombrePerfil, sizeof(e.nombrePerfil));
    ImGui::TextUnformatted(T("Avatar"));
    {
      float rr = 17 * dpi, paso = rr * 2 + 8 * dpi;
      ImVec2 p0 = ImGui::GetCursorScreenPos();
      for (int k = 0; k < kAvatares; ++k) {
        ImVec2 cc(p0.x + rr + k * paso, p0.y + rr + 3 * dpi);
        ImGui::SetCursorScreenPos(ImVec2(cc.x - rr, cc.y - rr));
        ImGui::PushID(k);
        if (ImGui::InvisibleButton("##av", ImVec2(rr * 2, rr * 2))) b.avatar = k;
        ImGui::PopID();
        dibujarAvatar(ImGui::GetWindowDrawList(), cc, rr, k, b.color, e.nombrePerfil);
        if (b.avatar == k)
          ImGui::GetWindowDrawList()->AddCircle(cc, rr + 3 * dpi, colorIm(c.acento), 40, 2.5f * dpi);
      }
      ImGui::SetCursorScreenPos(ImVec2(p0.x, p0.y + rr * 2 + 10 * dpi));
      ImGui::Dummy(ImVec2(1, 1));
    }
    ImGui::TextUnformatted(T("Color"));
    ImGui::SameLine();
    {
      float rgb[3] = {((b.color >> 24) & 0xFF) / 255.f, ((b.color >> 16) & 0xFF) / 255.f, ((b.color >> 8) & 0xFF) / 255.f};
      if (ImGui::ColorButton("##colorPerfil", ImVec4(rgb[0], rgb[1], rgb[2], 1), ImGuiColorEditFlags_NoTooltip,
                             ImVec2(ImGui::GetFrameHeight() * 1.6f, ImGui::GetFrameHeight())))
        ImGui::OpenPopup("##ruedaPerfil");
      if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Toca para abrir la rueda de colores"));
      if (ImGui::BeginPopup("##ruedaPerfil")) {  // la misma rueda de Personalizar
        ImGui::SetNextItemWidth(240 * dpi);
        if (ImGui::ColorPicker3("##rueda", rgb,
                                ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoInputs |
                                    ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoLabel))
          b.color = ((uint32_t)(rgb[0] * 255 + 0.5f) << 24) | ((uint32_t)(rgb[1] * 255 + 0.5f) << 16) |
                    ((uint32_t)(rgb[2] * 255 + 0.5f) << 8) | 0xFF;
        ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
        if (BotonAnimado(T("Listo"), ImVec2(240 * dpi, 0))) ImGui::CloseCurrentPopup();
        ImGui::PopStyleColor();
        ImGui::EndPopup();
      }
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ancho);
    ImGui::TextWrapped("%s", T("Tu perfil se guarda solo en este aparato, sin contraseñas ni internet. Más adelante "
                               "podrá servir para jugar en línea con Big Nemu."));
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    std::string limpio = limpiarNombrePerfil(e.nombrePerfil);
    float bw = (ancho - ImGui::GetStyle().ItemSpacing.x) / 2;
    ImGui::BeginDisabled(limpio.empty());
    ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
    if (BotonAnimado(e.perfil.creado() ? T("Guardar") : T("Crear perfil"), ImVec2(bw, 0))) {
      b.nombre = limpio;
      if (!b.creado()) b.id = nuevoIdPerfil();
      accion.tipo = AccionBiblioteca::GuardarPerfil;
      accion.perfil = b;
      ImGui::CloseCurrentPopup();
    }
    ImGui::PopStyleColor();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (BotonAnimado(T("Cancelar"), ImVec2(bw, 0))) ImGui::CloseCurrentPopup();
    if (e.perfil.creado()) {
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      if (BotonAnimado(T("Borrar perfil"), ImVec2(ancho, 0))) {
        accion.tipo = AccionBiblioteca::BorrarPerfil;
        ImGui::CloseCurrentPopup();
      }
      ImGui::PopStyleColor();
    }
    ImGui::EndPopup();
  }
  if (anchoCerrar > 0) {  // cerrar Big Nemu (útil en pantalla completa, donde no hay barra de Windows)
    ImGui::SameLine();
    if (BotonAnimado("X##cerrar", ImVec2(ImGui::GetFrameHeight(), 0))) ImGui::OpenPopup("###confirmarCerrar");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Cerrar Big Nemu"));
  }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopupModal((std::string(T("Cerrar Big Nemu")) + "###confirmarCerrar").c_str(), nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted(T("¿Quieres cerrar Big Nemu?"));
    ImGui::Spacing();
    if (BotonAnimado(T("Cerrar"), ImVec2(130 * dpi, 0))) {
      accion.tipo = AccionBiblioteca::CerrarPrograma;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (BotonAnimado(T("Cancelar"), ImVec2(130 * dpi, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
      ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
  }
  ImGui::SetCursorPosY(ImGui::GetStyle().WindowPadding.y + altoBarra + 12 * dpi);

  // ---- Dentro de una carpeta: botón para volver y el nombre ----
  if (!e.carpeta.empty() &&
      std::find(bib.carpetas().begin(), bib.carpetas().end(), e.carpeta) == bib.carpetas().end())
    e.carpeta.clear();  // la carpeta que se veía ya no existe
  bool buscando = e.filtro[0] || e.consola != 0;  // al buscar se ven los juegos de todas las carpetas
  if (!e.carpeta.empty() && !buscando) {
    ImGui::SetCursorPosX(ImGui::GetStyle().WindowPadding.x + 8 * dpi);
    if (BotonAnimado(T("< Atrás")) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false) && !ImGui::GetIO().WantTextInput ||
        ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false)) {
      e.carpeta.clear();
      e.enfocarTarjeta = true;
    }
    if (ImGui::BeginDragDropTarget()) {  // soltar un juego aquí lo saca de la carpeta
      if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("JUEGO"))
        accion = {AccionBiblioteca::MoverACarpeta, std::string((const char*)p->Data), ""};
      ImGui::EndDragDropTarget();
    }
    ImGui::SameLine(0, 14 * dpi);
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.25f);
    ImGui::TextUnformatted(e.carpeta.c_str());
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 4 * dpi));
  }

  // Clic derecho en un espacio vacío: crear carpeta
  if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
    ImGui::OpenPopup("##menuVacio");
  if (ImGui::BeginPopup("##menuVacio")) {
    if (ImGui::MenuItem(T("Nueva carpeta..."))) {
      e.pedirNombreCarpeta = true;
      e.renombrando.clear();
      e.nombreCarpeta[0] = 0;
            e.errorCarpeta.clear();
    }
    if (ImGui::MenuItem(T("Agregar juegos"))) accion.tipo = AccionBiblioteca::Agregar;
    ImGui::EndPopup();
  }

  // ---- Rejilla de juegos ----
  static const Consola kConsolasFiltro[] = {Consola::GB,  Consola::GB,   Consola::GBC, Consola::GBA,
                                            Consola::NES, Consola::SNES, Consola::N64};
  auto juegos = bib.listar(e.filtro, e.orden,
                           e.consola > 0 ? std::optional<Consola>(kConsolasFiltro[e.consola]) : std::nullopt,
                           buscando ? std::nullopt : std::optional<std::string>(e.carpeta));
  // En la biblioteca principal las carpetas van primero, como en una PC; al final, "Nueva carpeta".
  std::vector<std::string> carpetasVisibles;
  if (e.carpeta.empty() && !buscando) carpetasVisibles = bib.carpetas();
  bool tileNueva = e.carpeta.empty() && !buscando && (!juegos.empty() || !carpetasVisibles.empty());
  size_t total = carpetasVisibles.size() + juegos.size() + (tileNueva ? 1 : 0);
  if (total == 0) {
    const char* lineas[2] = {T("Ningún juego coincide con la búsqueda."), ""};
    if (!e.carpeta.empty() && !e.filtro[0] && e.consola == 0) {
      lineas[0] = T("Esta carpeta está vacía.");
      lineas[1] = T("Arrastra un juego a la carpeta, o clic derecho en el juego > «Mover a carpeta».");
    } else if (!e.filtro[0] && e.consola == 0) {
      lineas[0] = T("Todavía no tienes juegos.");
      lineas[1] = T("Arrastra juegos (.gba, .gb, .gbc, .nes, .sfc, .z64) aquí o usa «Agregar juegos».");
    }
    ImVec2 area = ImGui::GetContentRegionAvail();
    ImGui::SetCursorPosY(std::max(0.f, area.y / 2 - ImGui::GetTextLineHeightWithSpacing()));
    ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
    for (const char* l : lineas) {
      ImGui::SetCursorPosX(std::max(0.f, (area.x - ImGui::CalcTextSize(l).x) / 2));
      ImGui::TextUnformatted(l);
    }
    ImGui::PopStyleColor();
    if (!e.filtro[0] && e.consola == 0 && e.carpeta.empty()) {
      ImGui::Spacing();
      float bw = 300 * dpi;
      ImGui::SetCursorPosX(std::max(0.f, (area.x - bw) / 2));
      if (BotonAnimado(T("Descargar juegos gratis"), ImVec2(bw, 0))) accion.tipo = AccionBiblioteca::JuegosGratis;
    }
  } else {
    float tw = kTarjetaAncho * dpi, th = kTarjetaAlto * dpi, gap = 18 * dpi;
    float disponible = ImGui::GetContentRegionAvail().x;
    int columnas = std::max(1, (int)((disponible + gap) / (tw + gap)));
    float margen = std::max(0.f, (disponible - (columnas * tw + (columnas - 1) * gap)) / 2);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    std::string focoAhora;
    std::string idBoton, idBotonRespaldo;
    ImVec2 posBoton, posBotonRespaldo;
    for (size_t i = 0; i < total; ++i) {
      int col = (int)(i % columnas);
      if (col == 0) ImGui::SetCursorPosX(margen);
      else ImGui::SameLine(0, gap);
      if (i < carpetasVisibles.size() || i == total - 1 && tileNueva) {
        bool esNueva = i >= carpetasVisibles.size();
        const std::string nombre = esNueva ? std::string() : carpetasVisibles[i];
        ImGui::PushID(esNueva ? "##nueva" : nombre.c_str());
        ImVec2 a = ImGui::GetCursorScreenPos();
        bool pulsado = ImGui::InvisibleButton("##c", ImVec2(tw, th), ImGuiButtonFlags_EnableNav);
        if (e.enfocarTarjeta && i == 0) {
          ImGui::SetKeyboardFocusHere(-1);
          e.enfocarTarjeta = false;
        }
        bool encima = ImGui::IsItemHovered(), foco = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
        if (ImGui::IsItemFocused()) focoAhora = "carpeta:" + nombre;
        if (pulsado && !ImGui::IsPopupOpen("##menuCarpeta")) {
          if (esNueva) {
            e.pedirNombreCarpeta = true;
            e.renombrando.clear();
            e.nombreCarpeta[0] = 0;
            e.errorCarpeta.clear();
          } else {
            e.carpeta = nombre;  // abrir
            e.enfocarTarjeta = true;
            tema.sonar("elegir");
          }
        }
        std::vector<Juego> dentro;
        if (!esNueva) {
          dentro = bib.listar("", Orden::Recientes, std::nullopt, nombre);
          if (ImGui::BeginDragDropTarget()) {  // soltar un juego encima lo mete en la carpeta
            if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("JUEGO"))
              accion = {AccionBiblioteca::MoverACarpeta, std::string((const char*)p->Data), nombre};
            ImGui::EndDragDropTarget();
          }
          if (e.tactil && ImGui::IsItemActive() && ImGui::GetIO().MouseDownDuration[0] > 0.5f &&
              !ImGui::IsPopupOpen("##menuCarpeta"))
            ImGui::OpenPopup("##menuCarpeta");
          if (ImGui::BeginPopupContextItem("##menuCarpeta")) {
            if (ImGui::MenuItem(T("Abrir"))) e.carpeta = nombre;
            if (ImGui::MenuItem(T("Renombrar..."))) {
              e.pedirNombreCarpeta = true;
              e.renombrando = nombre;
              std::snprintf(e.nombreCarpeta, sizeof e.nombreCarpeta, "%s", nombre.c_str());
              e.errorCarpeta.clear();
            }
            if (ImGui::MenuItem(T("Borrar carpeta"))) accion = {AccionBiblioteca::BorrarCarpeta, nombre};
            ImGui::EndPopup();
          }
        }
        float t = animarUltimo(pulsado, 14 * dpi);
        float s = 4 * dpi * t;
        dibujarCarpeta(dl, ImVec2(a.x - s, a.y - s), ImVec2(a.x + tw + s, a.y + th + s), esNueva, nombre, dentro,
                       encima || foco, bib, tema, dpi);
        ImGui::PopID();
        continue;
      }
      const Juego& j = juegos[i - carpetasVisibles.size()];
      ImGui::PushID(j.id.c_str());
      ImVec2 a = ImGui::GetCursorScreenPos();
      ImGui::SetNextItemAllowOverlap();  // el botón "Portada" va encima de la tarjeta
      bool pulsado = ImGui::InvisibleButton("##t", ImVec2(tw, th), ImGuiButtonFlags_EnableNav);
      // La tarjeta elegida (o la primera) recibe el foco al entrar con teclado o control.
      if (e.enfocarTarjeta && (e.seleccionado.empty() ? i == 0 : e.seleccionado == j.id)) {
        ImGui::SetKeyboardFocusHere(-1);
        e.enfocarTarjeta = false;
      }
      bool encima = ImGui::IsItemHovered();
      bool foco = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
      if (ImGui::IsItemFocused()) focoAhora = j.id;
      // Celular: mantener presionado medio segundo (sin arrastrar) abre el menú del juego
      bool menuPorToque = e.tactil && ImGui::IsItemActive() && ImGui::GetIO().MouseDownDuration[0] > 0.5f &&
                          ImGui::GetMouseDragDelta(0).x * ImGui::GetMouseDragDelta(0).x +
                                  ImGui::GetMouseDragDelta(0).y * ImGui::GetMouseDragDelta(0).y <
                              100 && !ImGui::IsPopupOpen("##menu");
      if (menuPorToque) {
        ImGui::OpenPopup("##menu");
        e.seleccionado = j.id;
      }
      if (pulsado && !ImGui::IsPopupOpen("##menu")) {
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
          // celular: tocar el juego que ya estaba elegido lo abre (como en la 3DS)
          if (e.tactil && e.seleccionado == j.id) accion = {AccionBiblioteca::Jugar, j.id};
          e.seleccionado = j.id;
        } else {
          accion = {AccionBiblioteca::Jugar, j.id};  // Enter o botón A del control
        }
      }
      if (encima && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) accion = {AccionBiblioteca::Jugar, j.id};
      if (ImGui::IsItemFocused() &&
          (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp)))
        e.confirmarEliminar = j.id;
      if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_GamepadFaceLeft))
        accion = {AccionBiblioteca::PonerPortada, j.id};
      if (ImGui::BeginDragDropSource()) {  // arrastrar el juego a una carpeta
        ImGui::SetDragDropPayload("JUEGO", j.id.c_str(), j.id.size() + 1);
        ImGui::Text(T("Mover %s"), j.titulo.c_str());
        ImGui::EndDragDropSource();
      }
      bool tienePortada = !bib.rutaPortada(j).empty();
      if (ImGui::BeginPopupContextItem("##menu")) {
        if (ImGui::MenuItem(T("Jugar"))) accion = {AccionBiblioteca::Jugar, j.id};
        if (ImGui::MenuItem(T("Poner portada..."))) accion = {AccionBiblioteca::PonerPortada, j.id};
        if (tienePortada && ImGui::MenuItem(T("Quitar portada"))) accion = {AccionBiblioteca::QuitarPortada, j.id};
        if (ImGui::BeginMenu(T("Mover a carpeta"))) {
          for (const auto& nombre : bib.carpetas())
            if (ImGui::MenuItem(nombre.c_str(), nullptr, j.carpeta == nombre))
              accion = {AccionBiblioteca::MoverACarpeta, j.id, nombre};
          if (!bib.carpetas().empty()) ImGui::Separator();
          if (ImGui::MenuItem(T("Nueva carpeta..."))) {
            e.pedirNombreCarpeta = true;
            e.renombrando.clear();
            e.moverAlCrear = j.id;
            e.nombreCarpeta[0] = 0;
            e.errorCarpeta.clear();
          }
          ImGui::EndMenu();
        }
        if (!j.carpeta.empty() && ImGui::MenuItem(T("Sacar de la carpeta")))
          accion = {AccionBiblioteca::MoverACarpeta, j.id, ""};
        if (ImGui::MenuItem(T("Eliminar"))) e.confirmarEliminar = j.id;
        ImGui::EndPopup();
      }
      bool sel = encima || foco || e.seleccionado == j.id;
      float t = animarUltimo(pulsado, 14 * dpi);  // crece suave al pasar el cursor y late al tocarla
      ImVec2 b(a.x + tw, a.y + th);
      float s = 4 * dpi * std::max(t, e.seleccionado == j.id ? 1.f : 0.f);  // pequeño realce
      a = ImVec2(a.x - s, a.y - s);
      b = ImVec2(b.x + s, b.y + s);
      dibujarTarjeta(dl, j, a, b, sel, tema, dpi, tienePortada ? tema.portada(bib.rutaPortada(j)) : nullptr, t);
      ImGui::PopID();
      // Tarjeta que mostrará el botón "Portada": la que está bajo el mouse; si no, la elegida
      ImVec2 a0 = ImGui::GetItemRectMin();
      if (ImGui::IsMouseHoveringRect(a0, ImVec2(a0.x + tw, a0.y + th), false)) {
        idBoton = j.id;
        posBoton = ImVec2(a0.x + tw, a0.y);
      } else if (idBoton.empty() && (foco || e.seleccionado == j.id)) {
        idBotonRespaldo = j.id;
        posBotonRespaldo = ImVec2(a0.x + tw, a0.y);
      }
    }
    if (idBoton.empty()) {
      idBoton = idBotonRespaldo;
      posBoton = posBotonRespaldo;
    }
    if (!idBoton.empty()) {  // botón "Portada" en la esquina de la tarjeta
      const char* etiqueta = T("Portada");
      ImVec2 ts = ImGui::CalcTextSize(etiqueta);
      float bw = ts.x + 16 * dpi;
      ImGui::SetCursorScreenPos(ImVec2(posBoton.x - bw - 8 * dpi, posBoton.y + 8 * dpi));
      ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8 * dpi, 3 * dpi));
      ImGui::PushStyleColor(ImGuiCol_Button, colorVec((c.panel & 0xFFFFFF00) | 0xD0));
      ImGui::PushID(idBoton.c_str());
      if (BotonAnimado(etiqueta, ImVec2(bw, 0))) accion = {AccionBiblioteca::PonerPortada, idBoton};
      ImGui::PopID();
      ImGui::PopStyleColor();
      ImGui::PopStyleVar();
    }
    if (!focoAhora.empty() && focoAhora != e.conFoco && ImGui::GetIO().NavVisible) tema.sonar("mover");
    e.conFoco = focoAhora;
  }
  // ---- Botón fijo abajo a la derecha: juegos homebrew gratis ----
  {
    const char* t = T("Juegos gratis");
    ImVec2 ts = ImGui::CalcTextSize(t);
    float bw = ts.x + ImGui::GetStyle().FramePadding.x * 2 + 8 * dpi;
    ImGui::SetCursorScreenPos(ImVec2(vp->Pos.x + vp->Size.x - bw - 20 * dpi,
                                     vp->Pos.y + vp->Size.y - ImGui::GetFrameHeight() - 20 * dpi));
    if (BotonAnimado(t, ImVec2(bw, 0))) accion.tipo = AccionBiblioteca::JuegosGratis;
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("%s", T("Abre Homebrew Hub: juegos gratis y legales hechos por fans para GB, GBC y GBA."));
  }

  // ---- Nombre de carpeta (nueva o renombrar) ----
  const char* tituloCarpeta = e.renombrando.empty() ? T("Nueva carpeta") : T("Renombrar carpeta");
  std::string idVentana = std::string(tituloCarpeta) + "###carpeta";
  if (e.pedirNombreCarpeta) {
    ImGui::OpenPopup(idVentana.c_str());
    e.pedirNombreCarpeta = false;
  }
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopupModal(idVentana.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(300 * dpi);
    bool enter = ImGui::InputTextWithHint("##nombre", T("Nombre de la carpeta"), e.nombreCarpeta,
                                          sizeof e.nombreCarpeta, ImGuiInputTextFlags_EnterReturnsTrue);
    if (!e.errorCarpeta.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.acento));
      ImGui::TextUnformatted(T(e.errorCarpeta.c_str()));
      ImGui::PopStyleColor();
    }
    ImGui::Spacing();
    if (BotonAnimado(T("Listo"), ImVec2(145 * dpi, 0)) || enter) {
      // la biblioteca revisa el nombre; si hay error, App lo deja en errorCarpeta y se vuelve a abrir
      accion = e.renombrando.empty() ? AccionBiblioteca{AccionBiblioteca::CrearCarpeta, e.moverAlCrear, e.nombreCarpeta}
                                     : AccionBiblioteca{AccionBiblioteca::RenombrarCarpeta, e.renombrando, e.nombreCarpeta};
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (BotonAnimado(T("Cancelar"), ImVec2(145 * dpi, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
      e.moverAlCrear.clear();
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  // ---- Confirmar eliminación ----
  if (!e.confirmarEliminar.empty()) ImGui::OpenPopup(T("Quitar juego"));
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopupModal(T("Quitar juego"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    const Juego* j = bib.buscar(e.confirmarEliminar);
    if (!j) {
      e.confirmarEliminar.clear();
      ImGui::CloseCurrentPopup();
    } else {
      ImGui::Text(T("¿Quitar %s de la biblioteca?"), j->titulo.c_str());
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextUnformatted(T("Tus partidas guardadas se conservan."));
      ImGui::PopStyleColor();
      ImGui::Spacing();
      if (BotonAnimado(T("Quitar"), ImVec2(140 * dpi, 0))) {
        accion = {AccionBiblioteca::Eliminar, j->id};
        e.confirmarEliminar.clear();
        ImGui::CloseCurrentPopup();
      }
      ImGui::SameLine();
      if (BotonAnimado(T("Cancelar"), ImVec2(140 * dpi, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
          ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight)) {
        e.confirmarEliminar.clear();
        ImGui::CloseCurrentPopup();
      }
      ImGui::SetItemDefaultFocus();
    }
    ImGui::EndPopup();
  }

  ImGui::End();
  if (accion.tipo == AccionBiblioteca::Jugar) tema.sonar("elegir");
  return accion;
}

// Aviso temporal abajo a la izquierda; se dibuja en todas las pantallas (también jugando).
void dibujarAviso(const EstadoVistaBiblioteca& e, Tema& tema) {
  double ahora = ImGui::GetTime();
  if (e.mensaje.empty() || ahora >= e.mensajeHasta) return;
  const ColoresTema& c = tema.config().colores;
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  float dpi = tema.escalaDpi();
  ImVec2 ts = ImGui::CalcTextSize(e.mensaje.c_str());
  ImVec2 p(vp->Pos.x + 20 * dpi, vp->Pos.y + vp->Size.y - ts.y - 34 * dpi);
  ImDrawList* fg = ImGui::GetForegroundDrawList();
  fg->AddRectFilled(ImVec2(p.x - 12 * dpi, p.y - 8 * dpi), ImVec2(p.x + ts.x + 12 * dpi, p.y + ts.y + 8 * dpi),
                    colorIm(c.panel), 10 * dpi);
  fg->AddText(p, colorIm(c.texto), e.mensaje.c_str());
}
