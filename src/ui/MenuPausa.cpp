#include "ui/BotonAnimado.h"
#include "ui/Vistas.h"

AccionPausa dibujarPausa(const std::string& titulo, int& espacio, const std::array<bool, 4>& ocupado, Tema& tema) {
  AccionPausa accion = AccionPausa::Nada;
  const ColoresTema& c = tema.config().colores;
  float dpi = tema.escalaDpi();
  ImGuiViewport* vp = ImGui::GetMainViewport();
  ImVec2 tam(420 * dpi, 0);

  // Oscurece el juego detrás
  ImGui::GetBackgroundDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                                IM_COL32(0, 0, 0, 150));
  ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(tam);
  SDL_Texture* panel = tema.imagen("pausa");
  if (panel) ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
  ImGui::Begin("##pausa", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_AlwaysAutoResize);
  if (panel) {
    ImGui::PopStyleColor();
    ImVec2 a = ImGui::GetWindowPos(), s = ImGui::GetWindowSize();
    dibujarNueveCortes(ImGui::GetWindowDrawList(), panel, a, ImVec2(a.x + s.x, a.y + s.y), 120.f, 60.f * dpi);
    ImGui::Dummy(ImVec2(0, 26 * dpi));  // deja libre la franja decorativa de arriba
  }

  float ancho = tam.x - 2 * ImGui::GetStyle().WindowPadding.x;
  ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.4f);
  ImGui::TextUnformatted(T("Pausa"));
  ImGui::PopFont();
  ImGui::PushStyleColor(ImGuiCol_Text, colorVec(c.textoSecundario));
  ImGui::PushTextWrapPos(0);
  ImGui::TextUnformatted(titulo.c_str());
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::Spacing();

  ImVec2 boton(ancho, 0);
  ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
  if (BotonAnimado(T("Continuar"), boton)) accion = AccionPausa::Continuar;
  ImGui::PopStyleColor();
  if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

  ImGui::Spacing();
  ImGui::TextUnformatted(T("Espacio de guardado"));
  float g = ImGui::GetStyle().ItemSpacing.x;
  float w = (ancho - 3 * g) / 4;
  for (int i = 1; i <= 4; ++i) {
    if (i > 1) ImGui::SameLine();
    char etiqueta[32];
    snprintf(etiqueta, sizeof etiqueta, "%d%s##esp%d", i, ocupado[i - 1] ? "" : T(" (vacío)"), i);
    bool activo = espacio == i;
    if (activo) ImGui::PushStyleColor(ImGuiCol_Button, colorVec(c.acento));
    if (BotonAnimado(etiqueta, ImVec2(w, 0))) espacio = i;
    if (activo) ImGui::PopStyleColor();
  }
  if (BotonAnimado(T("Guardar estado"), boton)) accion = AccionPausa::Guardar;
  ImGui::BeginDisabled(!ocupado[espacio - 1]);
  if (BotonAnimado(T("Cargar estado"), boton)) accion = AccionPausa::Cargar;
  ImGui::EndDisabled();
  ImGui::Spacing();
  if (BotonAnimado(T("Reiniciar"), boton)) accion = AccionPausa::Reiniciar;
  if (BotonAnimado(T("Volver a la biblioteca"), boton)) accion = AccionPausa::Salir;
  ImGui::End();
  return accion;
}
