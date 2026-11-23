#include <algorithm>
#include <cmath>

#include "ui/Vistas.h"

namespace {

constexpr float kTarjetaAncho = 180.f;
constexpr float kTarjetaAlto = 200.f;

uint32_t colorConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return 0x6A4FC8FF;
    case Consola::GBC: return 0x1FA39AFF;
    default: return 0x7E9A3AFF;
  }
}
const char* siglaConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "GBA";
    case Consola::GBC: return "GBC";
    default: return "GB";
  }
}
const char* imagenConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "consola-gba";
    case Consola::GBC: return "consola-gbc";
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

void dibujarTarjeta(ImDrawList* dl, const Juego& j, ImVec2 a, ImVec2 b, bool seleccionada, Tema& tema, float dpi) {
  const ColoresTema& c = tema.config().colores;
  SDL_Texture* marco = tema.imagen(seleccionada ? "tarjeta-seleccionada" : "tarjeta");
  if (!marco && seleccionada) marco = tema.imagen("tarjeta");
  float r = 14 * dpi;
  if (marco) {
    dibujarCubriendo(dl, marco, a, b);
  } else {
    dl->AddRectFilled(a, b, colorIm(seleccionada ? c.botonEncima : c.boton), r);
  }
  if (seleccionada && !tema.imagen("tarjeta-seleccionada"))
    dl->AddRect(a, b, colorIm(c.acento), r, 0, 3 * dpi);

  float pad = 12 * dpi;
  ImVec2 ia(a.x + pad, a.y + pad), ib(b.x - pad, a.y + (b.y - a.y) * 0.62f);
  if (SDL_Texture* icono = tema.imagen(imagenConsola(j.consola))) {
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
  ImGui::TextUnformatted("Música");
  ImGui::PopFont();
  ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
  if (m.canciones.empty()) {
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 320 * dpi);
    ImGui::TextUnformatted("Agrega tus canciones .mp3 para escucharlas mientras eliges juego. "
                           "También puedes arrastrarlas a la ventana.");
    ImGui::PopTextWrapPos();
  } else {
    ImGui::Text("%s %s", m.sonando ? "Sonando:" : "En pausa:", m.actual.c_str());
  }
  ImGui::PopStyleColor();
  ImGui::Spacing();
  float ancho = 320 * dpi;
  if (!m.canciones.empty()) {
    float b = (ancho - ImGui::GetStyle().ItemSpacing.x) / 2;
    ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
    if (ImGui::Button(m.sonando ? "Pausar" : "Reproducir", ImVec2(b, 0))) accion.tipo = AccionBiblioteca::MusicaPausar;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (ImGui::Button("Siguiente", ImVec2(b, 0))) accion.tipo = AccionBiblioteca::MusicaSiguiente;
    ImGui::SetNextItemWidth(ancho);
    if (ImGui::SliderInt("##volmus", &m.volumen, 0, 100, "Volumen %d%%")) accion.tipo = AccionBiblioteca::MusicaVolumen;
    ImGui::Spacing();
    ImGui::BeginChild("##canciones", ImVec2(ancho, std::min(260 * dpi, m.canciones.size() * ImGui::GetTextLineHeightWithSpacing() + 8 * dpi)));
    for (const auto& s : m.canciones) {
      ImGui::PushID(s.c_str());
      float quitar = ImGui::CalcTextSize("Quitar").x + ImGui::GetStyle().FramePadding.x * 2;
      if (ImGui::Selectable(s.c_str(), s == m.actual, 0, ImVec2(ancho - quitar - 16 * dpi, 0)))
        accion = {AccionBiblioteca::MusicaElegir, s};
      ImGui::SameLine(ancho - quitar - 8 * dpi);
      if (ImGui::SmallButton("Quitar")) accion = {AccionBiblioteca::MusicaQuitar, s};
      ImGui::PopID();
    }
    ImGui::EndChild();
  }
  if (ImGui::Button("Agregar canciones (.mp3)", ImVec2(ancho, 0))) accion.tipo = AccionBiblioteca::AgregarMusica;
}
}  // namespace

AccionBiblioteca dibujarBiblioteca(const Biblioteca& bib, EstadoVistaBiblioteca& e, Tema& tema, InfoMusica& musica) {
  AccionBiblioteca accion;
  const ColoresTema& c = tema.config().colores;
  float dpi = tema.escalaDpi();
  ImGuiViewport* vp = ImGui::GetMainViewport();

  // Fondo
  ImDrawList* fondo = ImGui::GetBackgroundDrawList();
  ImVec2 va = vp->Pos, vb(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y);
  if (SDL_Texture* t = tema.imagen("fondo")) {
    dibujarCubriendo(fondo, t, va, vb);
  } else {
    fondo->AddRectFilledMultiColor(va, vb, IM_COL32(28, 24, 40, 255), IM_COL32(28, 24, 40, 255),
                                   IM_COL32(14, 12, 20, 255), IM_COL32(14, 12, 20, 255));
  }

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
  float altoBarra = 56 * dpi;
  if (SDL_Texture* logo = tema.imagen("logo")) {
    float tw, th;
    SDL_GetTextureSize(logo, &tw, &th);
    float h = altoBarra, w = tw * h / th;
    ImGui::Image(refTextura(logo), ImVec2(w, h));
  } else {
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.8f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (altoBarra - ImGui::GetFontSize()) / 2);
    ImGui::TextUnformatted("Mis juegos");
    ImGui::PopFont();
  }
  float finLogo = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;

  float anchoBotones = 150 * dpi;  // "Agregar juegos"
  float anchoAjustes = 104 * dpi;
  float anchoFondo = 96 * dpi;
  float anchoMusica = 96 * dpi;
  bool hayFondos = tema.cantidadFondos() > 1;
  float anchoBuscar = 240 * dpi;
  float anchoOrden = 130 * dpi;
  float derecha = ImGui::GetWindowContentRegionMax().x;
  float y = ImGui::GetStyle().WindowPadding.y + (altoBarra - ImGui::GetFrameHeight()) / 2;
  float x = derecha - (anchoBuscar + anchoOrden + anchoBotones + anchoAjustes + 3 * ImGui::GetStyle().ItemSpacing.x +
                       (hayFondos ? anchoFondo + ImGui::GetStyle().ItemSpacing.x : 0) + anchoMusica +
                       ImGui::GetStyle().ItemSpacing.x);
  float minimo = finLogo + 24 * dpi;
  if (x < minimo) {  // ventana angosta: el buscador cede espacio
    anchoBuscar = std::max(120 * dpi, anchoBuscar - (minimo - x));
    x = minimo;
  }
  ImGui::SetCursorPos(ImVec2(x, y));
  ImGui::SetNextItemWidth(anchoBuscar);
  ImGui::InputTextWithHint("##buscar", "Buscar...", e.filtro, sizeof e.filtro);
  ImGui::SameLine();
  ImGui::SetNextItemWidth(anchoOrden);
  const char* ordenes[] = {"Recientes", "A - Z"};
  int orden = e.orden == Orden::Recientes ? 0 : 1;
  if (ImGui::Combo("##orden", &orden, ordenes, 2)) e.orden = orden == 0 ? Orden::Recientes : Orden::Nombre;
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
  if (ImGui::Button("Agregar juegos", ImVec2(anchoBotones, 0))) accion.tipo = AccionBiblioteca::Agregar;
  ImGui::PopStyleColor();
  ImGui::SameLine();
  if (ImGui::Button("Música", ImVec2(anchoMusica, 0))) ImGui::OpenPopup("##musica");
  if (ImGui::BeginPopup("##musica")) {
    menuMusica(musica, accion, c, dpi);
    ImGui::EndPopup();
  }
  ImGui::SameLine();
  if (hayFondos) {
    if (ImGui::Button("Fondo", ImVec2(anchoFondo, 0))) ImGui::OpenPopup("##fondos");
    if (ImGui::BeginPopup("##fondos")) {
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextUnformatted("Elige un fondo");
      ImGui::PopStyleColor();
      ImGui::Separator();
      std::string actual = tema.nombreFondo();
      for (const auto& n : tema.nombresFondos()) {
        if (ImGui::Selectable(n.c_str(), n == actual, 0, ImVec2(240 * dpi, 0))) accion = {AccionBiblioteca::ElegirFondo, n};
        if (n == actual && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
      }
      ImGui::EndPopup();
    }
    ImGui::SameLine();
  }
  if (ImGui::Button("Ajustes", ImVec2(anchoAjustes, 0))) accion.tipo = AccionBiblioteca::AbrirAjustes;
  ImGui::SetCursorPosY(ImGui::GetStyle().WindowPadding.y + altoBarra + 16 * dpi);

  // ---- Rejilla de juegos ----
  auto juegos = bib.listar(e.filtro, e.orden);
  if (juegos.empty()) {
    const char* lineas[2] = {"Ningún juego coincide con la búsqueda.", ""};
    if (!e.filtro[0]) {
      lineas[0] = "Todavía no tienes juegos.";
      lineas[1] = "Arrastra archivos .gba, .gb o .gbc aquí o usa «Agregar juegos».";
    }
    ImVec2 area = ImGui::GetContentRegionAvail();
    ImGui::SetCursorPosY(std::max(0.f, area.y / 2 - ImGui::GetTextLineHeightWithSpacing()));
    ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
    for (const char* l : lineas) {
      ImGui::SetCursorPosX(std::max(0.f, (area.x - ImGui::CalcTextSize(l).x) / 2));
      ImGui::TextUnformatted(l);
    }
    ImGui::PopStyleColor();
    if (!e.filtro[0]) {
      ImGui::Spacing();
      float bw = 300 * dpi;
      ImGui::SetCursorPosX(std::max(0.f, (area.x - bw) / 2));
      if (ImGui::Button("Descargar juegos gratis", ImVec2(bw, 0))) accion.tipo = AccionBiblioteca::JuegosGratis;
    }
  } else {
    float tw = kTarjetaAncho * dpi, th = kTarjetaAlto * dpi, gap = 18 * dpi;
    float disponible = ImGui::GetContentRegionAvail().x;
    int columnas = std::max(1, (int)((disponible + gap) / (tw + gap)));
    float margen = std::max(0.f, (disponible - (columnas * tw + (columnas - 1) * gap)) / 2);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    std::string focoAhora;
    for (size_t i = 0; i < juegos.size(); ++i) {
      const Juego& j = juegos[i];
      int col = (int)(i % columnas);
      if (col == 0) ImGui::SetCursorPosX(margen);
      else ImGui::SameLine(0, gap);
      ImGui::PushID(j.id.c_str());
      ImVec2 a = ImGui::GetCursorScreenPos();
      bool pulsado = ImGui::InvisibleButton("##t", ImVec2(tw, th), ImGuiButtonFlags_EnableNav);
      // La tarjeta elegida (o la primera) recibe el foco al entrar con teclado o control.
      if (e.enfocarTarjeta && (e.seleccionado.empty() ? i == 0 : e.seleccionado == j.id)) {
        ImGui::SetKeyboardFocusHere(-1);
        e.enfocarTarjeta = false;
      }
      bool encima = ImGui::IsItemHovered();
      bool foco = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
      if (ImGui::IsItemFocused()) focoAhora = j.id;
      if (pulsado) {
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) e.seleccionado = j.id;
        else accion = {AccionBiblioteca::Jugar, j.id};  // Enter o botón A del control
      }
      if (encima && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) accion = {AccionBiblioteca::Jugar, j.id};
      if (ImGui::IsItemFocused() &&
          (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp)))
        e.confirmarEliminar = j.id;
      if (ImGui::BeginPopupContextItem("##menu")) {
        if (ImGui::MenuItem("Jugar")) accion = {AccionBiblioteca::Jugar, j.id};
        if (ImGui::MenuItem("Eliminar")) e.confirmarEliminar = j.id;
        ImGui::EndPopup();
      }
      bool sel = encima || foco || e.seleccionado == j.id;
      ImVec2 b(a.x + tw, a.y + th);
      if (sel) {
        float s = 4 * dpi;  // pequeño realce al seleccionar
        a = ImVec2(a.x - s, a.y - s);
        b = ImVec2(b.x + s, b.y + s);
      }
      dibujarTarjeta(dl, j, a, b, sel, tema, dpi);
      ImGui::PopID();
    }
    if (!focoAhora.empty() && focoAhora != e.conFoco && ImGui::GetIO().NavVisible) tema.sonar("mover");
    e.conFoco = focoAhora;
  }
  // ---- Botón fijo abajo a la derecha: juegos homebrew gratis ----
  {
    const char* t = "Juegos gratis";
    ImVec2 ts = ImGui::CalcTextSize(t);
    float bw = ts.x + ImGui::GetStyle().FramePadding.x * 2 + 8 * dpi;
    ImGui::SetCursorScreenPos(ImVec2(vp->Pos.x + vp->Size.x - bw - 20 * dpi,
                                     vp->Pos.y + vp->Size.y - ImGui::GetFrameHeight() - 20 * dpi));
    if (ImGui::Button(t, ImVec2(bw, 0))) accion.tipo = AccionBiblioteca::JuegosGratis;
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("Abre Homebrew Hub: juegos gratis y legales hechos por fans para GB, GBC y GBA.");
  }

  // ---- Mensaje temporal ----
  double ahora = ImGui::GetTime();
  if (!e.mensaje.empty() && ahora < e.mensajeHasta) {
    ImVec2 ts = ImGui::CalcTextSize(e.mensaje.c_str());
    ImVec2 p(vp->Pos.x + 20 * dpi, vp->Pos.y + vp->Size.y - ts.y - 34 * dpi);
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    fg->AddRectFilled(ImVec2(p.x - 12 * dpi, p.y - 8 * dpi), ImVec2(p.x + ts.x + 12 * dpi, p.y + ts.y + 8 * dpi),
                      colorIm(c.panel), 10 * dpi);
    fg->AddText(p, colorIm(c.texto), e.mensaje.c_str());
  }

  // ---- Confirmar eliminación ----
  if (!e.confirmarEliminar.empty()) ImGui::OpenPopup("Quitar juego");
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopupModal("Quitar juego", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    const Juego* j = bib.buscar(e.confirmarEliminar);
    if (!j) {
      e.confirmarEliminar.clear();
      ImGui::CloseCurrentPopup();
    } else {
      ImGui::Text("¿Quitar %s de la biblioteca?", j->titulo.c_str());
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextUnformatted("Tus partidas guardadas se conservan.");
      ImGui::PopStyleColor();
      ImGui::Spacing();
      if (ImGui::Button("Quitar", ImVec2(140 * dpi, 0))) {
        accion = {AccionBiblioteca::Eliminar, j->id};
        e.confirmarEliminar.clear();
        ImGui::CloseCurrentPopup();
      }
      ImGui::SameLine();
      if (ImGui::Button("Cancelar", ImVec2(140 * dpi, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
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
