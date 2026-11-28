#include "imgui.h"
#include "emu/Nucleo.h"
#include "ui/Vistas.h"

// Dibuja los botones táctiles encima del juego: semitransparentes, más claros al apretarlos.
void dibujarCapaTactil(const std::vector<BotonTactil>& botones, uint32_t apretados, ImVec2 pausa, float radioPausa,
                       Tema& tema) {
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  const ImU32 fondo = IM_COL32(255, 255, 255, 46), fondoActivo = IM_COL32(255, 255, 255, 120);
  const ImU32 borde = IM_COL32(255, 255, 255, 90), texto = IM_COL32(255, 255, 255, 200);
  float dpi = tema.escalaDpi();
  for (const auto& b : botones) {
    ImVec2 c(b.cx, b.cy);
    if (b.nombre == "Cruceta") {  // cruz dentro de un círculo
      float r = b.radio, g = r * 0.34f;
      dl->AddCircleFilled(c, r, IM_COL32(255, 255, 255, 22), 48);
      dl->AddCircle(c, r, borde, 48, 1.5f * dpi);
      struct { uint32_t bit; ImVec2 a, b; } brazos[] = {
          {Boton::Arriba, ImVec2(c.x - g, c.y - r * 0.85f), ImVec2(c.x + g, c.y - g)},
          {Boton::Abajo, ImVec2(c.x - g, c.y + g), ImVec2(c.x + g, c.y + r * 0.85f)},
          {Boton::Izquierda, ImVec2(c.x - r * 0.85f, c.y - g), ImVec2(c.x - g, c.y + g)},
          {Boton::Derecha, ImVec2(c.x + g, c.y - g), ImVec2(c.x + r * 0.85f, c.y + g)}};
      dl->AddRectFilled(ImVec2(c.x - g, c.y - g), ImVec2(c.x + g, c.y + g), fondo);
      for (const auto& br : brazos)
        dl->AddRectFilled(br.a, br.b, (apretados & br.bit) ? fondoActivo : fondo, 6 * dpi);
      continue;
    }
    bool activo = (apretados & b.bits) != 0;
    dl->AddCircleFilled(c, b.radio, activo ? fondoActivo : fondo, 40);
    dl->AddCircle(c, b.radio, borde, 40, 1.5f * dpi);
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * (b.nombre.size() > 1 ? 0.9f : 1.4f));
    ImVec2 ts = ImGui::CalcTextSize(b.nombre.c_str());
    dl->AddText(ImVec2(c.x - ts.x / 2, c.y - ts.y / 2), texto, b.nombre.c_str());
    ImGui::PopFont();
  }
  // Pausa: dos barritas arriba al centro
  dl->AddCircleFilled(pausa, radioPausa, IM_COL32(0, 0, 0, 90), 32);
  float bw = radioPausa * 0.18f, bh = radioPausa * 0.45f;
  dl->AddRectFilled(ImVec2(pausa.x - bw * 2.2f, pausa.y - bh), ImVec2(pausa.x - bw * 0.6f, pausa.y + bh), texto, 2);
  dl->AddRectFilled(ImVec2(pausa.x + bw * 0.6f, pausa.y - bh), ImVec2(pausa.x + bw * 2.2f, pausa.y + bh), texto, 2);
}
