#include <utility>
#include "core/Info.h"
#include "input/Controles.h"
#include "ui/BotonAnimado.h"
#include "ui/Vistas.h"

namespace {
const char* nombreBotonControl(int b) {
  if (const char* g = nombreGatillo(b)) return g;
  switch (b) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return T("A (abajo)");
    case SDL_GAMEPAD_BUTTON_EAST: return T("B (derecha)");
    case SDL_GAMEPAD_BUTTON_WEST: return T("X (izquierda)");
    case SDL_GAMEPAD_BUTTON_NORTH: return T("Y (arriba)");
    case SDL_GAMEPAD_BUTTON_BACK: return "Back / Select";
    case SDL_GAMEPAD_BUTTON_START: return "Start";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "LB";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "RB";
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return T("Cruceta arriba");
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return T("Cruceta abajo");
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return T("Cruceta izquierda");
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return T("Cruceta derecha");
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return T("Stick izquierdo");
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return T("Stick derecho");
    default: return T("Otro botón");
  }
}
}  // namespace

bool dibujarAjustes(Ajustes& a, EstadoVistaAjustes& e, Tema& tema) {
  bool cerrar = false;
  const ColoresTema& c = tema.config().colores;
  float dpi = tema.escalaDpi();
  ImGuiViewport* vp = ImGui::GetMainViewport();

  // Aplicar captura pendiente
  if (!e.esperandoTecla.empty() && e.teclaCapturada >= 0) {
    teclasDe(a, kGruposControles[e.grupoControles])[e.esperandoTecla] = e.teclaCapturada;
    e.esperandoTecla.clear();
  }
  if (!e.esperandoControl.empty() && e.botonCapturado >= 0) {
    controlDe(a, kGruposControles[e.grupoControles])[e.esperandoControl] = e.botonCapturado;
    e.esperandoControl.clear();
  }
  e.teclaCapturada = -1;
  e.botonCapturado = -1;

  // el fondo de la biblioteca sigue visible detrás
  tema.dibujarFondo(ImGui::GetBackgroundDrawList(), vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y));
  ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                                IM_COL32(0, 0, 0, 150));
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(std::min(680 * dpi, vp->Size.x - 40), std::min(660 * dpi, vp->Size.y - 40)));
  ImGui::Begin("##ajustes", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
  ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.4f);
  ImGui::TextUnformatted(T("Ajustes"));
  ImGui::PopFont();

  if (ImGui::BeginTabBar("##pestanas")) {
    if (ImGui::BeginTabItem("General")) {
      ImGui::Spacing();
      ImGui::TextUnformatted(T("Volumen"));
      ImGui::SetNextItemWidth(-1);
      ImGui::SliderInt("##vol", &a.volumen, 0, 100, "%d%%");
      ImGui::Spacing();
      ImGui::TextUnformatted(T("Tamaño de la pantalla de juego"));
      const char* escalas[] = {T("Ajustar a la ventana"), "2x", "3x", "4x", "5x", "6x"};
      int idx = a.escala == 0 ? 0 : a.escala - 1;
      ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("##escala", &idx, escalas, 6)) a.escala = idx == 0 ? 0 : idx + 1;
      ImGui::Spacing();
      ImGui::TextUnformatted(T("Idioma"));
      int idi = a.idioma == "en" ? 1 : 0;
      const char* idiomas[] = {"Español", "English"};
      ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("##idioma", &idi, idiomas, 2)) a.idioma = idi == 1 ? "en" : "es";
      ImGui::Spacing();
      ImGui::Checkbox(T("Pantalla completa (F11)"), &a.pantallaCompleta);
      ImGui::Checkbox(T("Suavizar la imagen del juego"), &a.suavizado);
      ImGui::Checkbox(T("Fondo en movimiento"), &a.fondoEnMovimiento);
      ImGui::Spacing();
      if (BotonAnimado(T("Traer juegos de una versión anterior..."), ImVec2(-1, 0)))
        ImGui::OpenPopup("###comoTraer");
      // Mini guía de cómo recuperar los juegos con sus partidas
      ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
      ImGui::SetNextWindowSize(ImVec2(520 * dpi, 0));
      if (ImGui::BeginPopupModal((std::string(T("Recuperar tus juegos y partidas")) + "###comoTraer").c_str(), nullptr,
                                 ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted(T("Big Nemu copia tus juegos, partidas guardadas, estados, portadas y canciones de "
                                 "GBUA Emulator o de una versión anterior. No borra ni reemplaza nada."));
        ImGui::Spacing();
        ImGui::TextUnformatted(T("Cómo hacerlo:"));
#if defined(__APPLE__)
        ImGui::TextWrapped("%s", T("Si GBUA Emulator estaba en esta Mac, Big Nemu ya trajo todo solo al abrirse por "
                                  "primera vez. Solo necesitas esto si tus datos vienen de otra Mac o de una copia."));
        ImGui::TextWrapped("%s", T("1. Toca «Elegir carpeta...»."));
        ImGui::TextWrapped("%s", T("2. Busca la carpeta «GBUA Emulator» (en otra Mac está en Biblioteca > Application "
                                  "Support; en el Finder: Cmd + Mayús + G y escribe ~/Library/Application Support)."));
        ImGui::TextWrapped("%s", T("3. Elígela y toca «Abrir». Listo."));
#else
        ImGui::TextWrapped("%s", T("1. Cierra GBUA Emulator si lo tienes abierto."));
        ImGui::TextWrapped("%s", T("2. Toca «Elegir carpeta...»."));
        ImGui::TextWrapped("%s", T("3. Busca la carpeta donde tenías GBUA Emulator (la que tiene GBUAEmulator.exe y la "
                                  "carpeta Datos). Puedes elegir esa carpeta o la carpeta Datos de adentro."));
        ImGui::TextWrapped("%s", T("4. Toca «Seleccionar carpeta». Listo."));
#endif
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
        ImGui::TextUnformatted(T("Si un juego ya está en Big Nemu, se queda la partida de Big Nemu."));
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        float bw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2;
        ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
        if (BotonAnimado(T("Elegir carpeta..."), ImVec2(bw, 0))) {
          e.pedirImportar = true;
          ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (BotonAnimado(T("Cancelar"), ImVec2(bw, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
      }
      ImGui::Spacing();
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextWrapped("%s", T("Mientras juegas: Esc abre la pausa y mantener la barra espaciadora acelera el juego."));
      ImGui::PopStyleColor();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(T("Controles"), nullptr, std::exchange(e.abrirControles, false) ? ImGuiTabItemFlags_SetSelected : 0)) {
      ImGui::Spacing();
      // Cada consola tiene sus propios controles
      const char* grupos[] = {T("Game Boy, GBC y GBA"), "NES", "Super Nintendo", "Nintendo 64"};
      ImGui::AlignTextToFramePadding();
      ImGui::TextUnformatted(T("Consola"));
      ImGui::SameLine();
      ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("##grupo", &e.grupoControles, grupos, 4)) {
        e.esperandoTecla.clear();
        e.esperandoControl.clear();
      }
      const std::string grupo = kGruposControles[e.grupoControles];
      auto& teclas = teclasDe(a, grupo);
      auto& control = controlDe(a, grupo);
      if (ImGui::BeginTable("##teclas", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY,
                            ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 2.2f))) {
        ImGui::TableSetupColumn(T("Botón"), ImGuiTableColumnFlags_WidthStretch, 0.8f);
        ImGui::TableSetupColumn(T("Teclado"), ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn(T("Control"), ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();
        for (const auto& n : botonesDeGrupo(grupo)) {
          ImGui::PushID(n.c_str());
          ImGui::TableNextRow();
          ImGui::TableNextColumn();
          ImGui::AlignTextToFramePadding();
          ImGui::TextUnformatted(T(n.c_str()));
          ImGui::TableNextColumn();
          std::string t = e.esperandoTecla == n ? T("Presiona una tecla...") : (teclas.count(n) ? nombreTecla(teclas.at(n)) : "-");
          if (BotonAnimado((t + "##k").c_str(), ImVec2(-1, 0))) {
            e.esperandoTecla = n;
            e.esperandoControl.clear();
          }
          ImGui::TableNextColumn();
          std::string g = e.esperandoControl == n ? T("Presiona un botón...") : (control.count(n) ? nombreBotonControl(control.at(n)) : T("- (usa el stick)"));
          if (BotonAnimado((g + "##g").c_str(), ImVec2(-1, 0))) {
            e.esperandoControl = n;
            e.esperandoTecla.clear();
          }
          ImGui::PopID();
        }
        ImGui::EndTable();
      }
      if (BotonAnimado(T("Restaurar predeterminados"))) restaurarControles(a, grupo);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(T("Acerca de"), nullptr, std::exchange(e.abrirAcercaDe, false) ? ImGuiTabItemFlags_SetSelected : 0)) {
      // Área con desplazamiento para que nada quede detrás del botón T("Listo")
      ImGui::BeginChild("##acerca", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 12 * dpi)));
      ImGui::Spacing();
      if (SDL_Texture* logo = tema.imagen("logo")) {
        float tw, th;
        SDL_GetTextureSize(logo, &tw, &th);
        float h = 64 * dpi;
        ImGui::Image(refTextura(logo), ImVec2(tw * h / th, h));
      }
      ImGui::Spacing();
      if (ImGui::BeginTable("##info", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthStretch, 0.8f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        for (const auto& [k, v] : infoPrograma(e.nucleos)) {
          ImGui::TableNextRow();
          ImGui::TableNextColumn();
          ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
          ImGui::TextUnformatted(T(k.c_str()));
          ImGui::PopStyleColor();
          ImGui::TableNextColumn();
          ImGui::TextWrapped("%s", T(v.c_str()));
        }
        ImGui::EndTable();
      }
      ImGui::Separator();
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextUnformatted(T("Tus juegos y partidas se guardan en:"));
      ImGui::PopStyleColor();
      ImGui::TextWrapped("%s", e.carpetaDatos.c_str());
      if (BotonAnimado(T("Abrir carpeta de datos"))) SDL_OpenURL(urlDeArchivo(e.carpetaDatos).c_str());
      ImGui::SameLine();
      if (BotonAnimado(T("Sitio de mGBA"))) SDL_OpenURL("https://mgba.io/");
      ImGui::Spacing();
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextWrapped("%s", T("La emulación es obra de mGBA, de Vicki Pfau (endrift) y colaboradores, con licencia "
                                 "MPL 2.0. También usa SDL, Dear ImGui, miniz, dr_mp3, nlohmann/json y stb_image. "
                                 "El arte, los fondos y los sonidos son originales. Licencias completas en LICENCIAS.txt."));
      ImGui::PopStyleColor();
      ImGui::EndChild();
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }

  ImGui::SetCursorPosY(ImGui::GetWindowHeight() - ImGui::GetFrameHeight() - ImGui::GetStyle().WindowPadding.y);
  ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
  if (BotonAnimado(T("Listo"), ImVec2(-1, 0))) cerrar = true;
  ImGui::PopStyleColor();
  ImGui::End();
  return cerrar;
}
