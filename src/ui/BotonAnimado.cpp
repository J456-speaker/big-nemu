#include "ui/BotonAnimado.h"

#include <unordered_map>

#include "core/Animacion.h"
#include "imgui_internal.h"

namespace {
struct Estado {
  float encima = 0;
  double tocadoEn = -1;
};
std::unordered_map<ImGuiID, Estado> estados;

ImVec4 mezclar(const ImVec4& a, const ImVec4& b, float t) {
  return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

void dibujarEfectos(Estado& s, ImVec2 a, ImVec2 b, float redondeo) {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
  if (s.encima > 0.01f) {  // brillo alrededor
    float g = 2.5f * s.encima;
    acento.w = 0.55f * s.encima;
    dl->AddRect(ImVec2(a.x - g, a.y - g), ImVec2(b.x + g, b.y + g), ImGui::GetColorU32(acento), redondeo + g, 0, 2.f);
  }
  double p = progresoPulso(s.tocadoEn, ImGui::GetTime());
  if (p >= 0) {  // pulso que crece y se apaga
    float g = 3.f + 12.f * (float)p;
    acento.w = 0.8f * (1.f - (float)p);
    dl->AddRect(ImVec2(a.x - g, a.y - g), ImVec2(b.x + g, b.y + g), ImGui::GetColorU32(acento), redondeo + g, 0,
                2.5f * (1.f - (float)p) + 0.5f);
  }
}
}  // namespace

float animarUltimo(bool tocado, float redondeo) {
  Estado& s = estados[ImGui::GetItemID()];
  bool activo = ImGui::IsItemHovered() || (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);
  s.encima = acercar(s.encima, activo ? 1.f : 0.f, ImGui::GetIO().DeltaTime, 0.15f);
  if (tocado) s.tocadoEn = ImGui::GetTime();
  dibujarEfectos(s, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), redondeo);
  return s.encima;
}

bool BotonAnimado(const char* etiqueta, const ImVec2& tam) {
  Estado& s = estados[ImGui::GetID(etiqueta)];
  const ImGuiStyle& st = ImGui::GetStyle();
  // Si quien llama cambió el color del botón (como el rosado de "Agregar juegos"), al pasar el
  // cursor se aclara ese mismo color; si no, va hacia el color "encima" del tema.
  const ImGuiContext& g = *GImGui;
  bool propio = !g.ColorStack.empty() && g.ColorStack.back().Col == ImGuiCol_Button;
  ImVec4 base = st.Colors[ImGuiCol_Button];
  ImVec4 destino = propio ? mezclar(base, ImVec4(1, 1, 1, base.w), 0.18f) : st.Colors[ImGuiCol_ButtonHovered];
  ImVec4 color = mezclar(base, destino, s.encima);
  ImGui::PushStyleColor(ImGuiCol_Button, color);
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);  // el cambio de color lo hace la animación
  bool r = ImGui::Button(etiqueta, tam);
  ImGui::PopStyleColor(2);
  animarUltimo(r, st.FrameRounding);
  return r;
}
