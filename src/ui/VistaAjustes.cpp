#include "input/Controles.h"
#include "ui/Vistas.h"

namespace {
const char* nombreBotonControl(int b) {
  switch (b) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return "A (abajo)";
    case SDL_GAMEPAD_BUTTON_EAST: return "B (derecha)";
    case SDL_GAMEPAD_BUTTON_WEST: return "X (izquierda)";
    case SDL_GAMEPAD_BUTTON_NORTH: return "Y (arriba)";
    case SDL_GAMEPAD_BUTTON_BACK: return "Back / Select";
    case SDL_GAMEPAD_BUTTON_START: return "Start";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "LB";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "RB";
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return "Cruceta arriba";
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "Cruceta abajo";
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "Cruceta izquierda";
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "Cruceta derecha";
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "Stick izquierdo";
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "Stick derecho";
    default: return "Otro botón";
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
    a.teclas[e.esperandoTecla] = e.teclaCapturada;
    e.esperandoTecla.clear();
  }
  if (!e.esperandoControl.empty() && e.botonCapturado >= 0) {
    a.botonesControl[e.esperandoControl] = e.botonCapturado;
    e.esperandoControl.clear();
  }
  e.teclaCapturada = -1;
  e.botonCapturado = -1;

  ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                                IM_COL32(0, 0, 0, 150));
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(std::min(680 * dpi, vp->Size.x - 40), std::min(600 * dpi, vp->Size.y - 40)));
  ImGui::Begin("##ajustes", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
  ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.4f);
  ImGui::TextUnformatted("Ajustes");
  ImGui::PopFont();

  if (ImGui::BeginTabBar("##pestanas")) {
    if (ImGui::BeginTabItem("General")) {
      ImGui::Spacing();
      ImGui::TextUnformatted("Volumen");
      ImGui::SetNextItemWidth(-1);
      ImGui::SliderInt("##vol", &a.volumen, 0, 100, "%d%%");
      ImGui::Spacing();
      ImGui::TextUnformatted("Tamaño de la pantalla de juego");
      const char* escalas[] = {"Ajustar a la ventana", "2x", "3x", "4x", "5x", "6x"};
      int idx = a.escala == 0 ? 0 : a.escala - 1;
      ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("##escala", &idx, escalas, 6)) a.escala = idx == 0 ? 0 : idx + 1;
      ImGui::Spacing();
      ImGui::Checkbox("Pantalla completa (F11)", &a.pantallaCompleta);
      ImGui::Checkbox("Suavizar la imagen del juego", &a.suavizado);
      ImGui::Spacing();
      ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
      ImGui::TextWrapped("Mientras juegas: Esc abre la pausa y mantener la barra espaciadora acelera el juego.");
      ImGui::PopStyleColor();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Controles")) {
      ImGui::Spacing();
      if (ImGui::BeginTable("##teclas", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp,
                            ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 2.2f))) {
        ImGui::TableSetupColumn("Botón", ImGuiTableColumnFlags_WidthStretch, 0.8f);
        ImGui::TableSetupColumn("Teclado", ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn("Control", ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableHeadersRow();
        for (const auto& n : kNombresBotones) {
          ImGui::PushID(n.c_str());
          ImGui::TableNextRow();
          ImGui::TableNextColumn();
          ImGui::AlignTextToFramePadding();
          ImGui::TextUnformatted(n.c_str());
          ImGui::TableNextColumn();
          std::string t = e.esperandoTecla == n ? "Presiona una tecla..." : nombreTecla(a.teclas[n]);
          if (ImGui::Button((t + "##k").c_str(), ImVec2(-1, 0))) {
            e.esperandoTecla = n;
            e.esperandoControl.clear();
          }
          ImGui::TableNextColumn();
          std::string g = e.esperandoControl == n ? "Presiona un botón..." : nombreBotonControl(a.botonesControl[n]);
          if (ImGui::Button((g + "##g").c_str(), ImVec2(-1, 0))) {
            e.esperandoControl = n;
            e.esperandoTecla.clear();
          }
          ImGui::PopID();
        }
        ImGui::EndTable();
      }
      if (ImGui::Button("Restaurar predeterminados")) {
        Ajustes d = ajustesPredeterminados();
        a.teclas = d.teclas;
        a.botonesControl = d.botonesControl;
      }
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }

  ImGui::SetCursorPosY(ImGui::GetWindowHeight() - ImGui::GetFrameHeight() - ImGui::GetStyle().WindowPadding.y);
  ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
  if (ImGui::Button("Listo", ImVec2(-1, 0))) cerrar = true;
  ImGui::PopStyleColor();
  ImGui::End();
  return cerrar;
}
