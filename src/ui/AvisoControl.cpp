// Aviso de "control conectado/desconectado": tarjeta arriba a la derecha con el nombre del control
// y, debajo, el dibujo de su forma (Xbox, PlayStation, Nintendo o genérico).
#include <algorithm>
#include <cmath>

#include "imgui.h"
#include "ui/Vistas.h"

namespace {
constexpr double kDuracion = 3.5, kEntrada = 0.35;

// Dibuja el control centrado en "c" con ancho "w" (alto ≈ w/2).
void dibujarControl(ImDrawList* dl, ImVec2 c, float w, EstiloControl estilo, bool conectado, float alfa) {
  auto col = [&](int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, (int)(a * alfa)); };
  ImU32 cuerpo = conectado ? col(235, 236, 245) : col(120, 122, 135);
  ImU32 borde = col(40, 30, 70);
  ImU32 detalle = col(60, 62, 80);
  float h = w * 0.46f, r = h * 0.42f;
  ImVec2 izq(c.x - w * 0.30f, c.y + h * 0.10f), der(c.x + w * 0.30f, c.y + h * 0.10f);
  // empuñaduras + cuerpo
  for (int paso = 0; paso < 2; ++paso) {
    ImU32 cc = paso == 0 ? borde : cuerpo;
    float g = paso == 0 ? w * 0.018f : 0;
    dl->AddCircleFilled(ImVec2(izq.x, izq.y + h * 0.18f), r + g, cc, 32);
    dl->AddCircleFilled(ImVec2(der.x, der.y + h * 0.18f), r + g, cc, 32);
    dl->AddRectFilled(ImVec2(c.x - w * 0.36f - g, c.y - h * 0.42f - g), ImVec2(c.x + w * 0.36f + g, c.y + h * 0.30f + g), cc,
                      h * 0.35f);
  }
  // gatillos
  dl->AddRectFilled(ImVec2(c.x - w * 0.36f, c.y - h * 0.52f), ImVec2(c.x - w * 0.18f, c.y - h * 0.40f), detalle, h * 0.06f);
  dl->AddRectFilled(ImVec2(c.x + w * 0.18f, c.y - h * 0.52f), ImVec2(c.x + w * 0.36f, c.y - h * 0.40f), detalle, h * 0.06f);

  auto stick = [&](ImVec2 p) {
    dl->AddCircleFilled(p, h * 0.15f, detalle, 24);
    dl->AddCircleFilled(p, h * 0.10f, col(100, 102, 120), 24);
  };
  auto cruceta = [&](ImVec2 p) {
    float a = h * 0.17f, b = h * 0.055f;
    dl->AddRectFilled(ImVec2(p.x - a, p.y - b), ImVec2(p.x + a, p.y + b), detalle, 2);
    dl->AddRectFilled(ImVec2(p.x - b, p.y - a), ImVec2(p.x + b, p.y + a), detalle, 2);
  };
  auto botones = [&](ImVec2 p, ImU32 arriba, ImU32 derecha, ImU32 abajo, ImU32 izquierda) {
    float d = h * 0.14f, rb = h * 0.065f;
    dl->AddCircleFilled(ImVec2(p.x, p.y - d), rb, arriba, 16);
    dl->AddCircleFilled(ImVec2(p.x + d, p.y), rb, derecha, 16);
    dl->AddCircleFilled(ImVec2(p.x, p.y + d), rb, abajo, 16);
    dl->AddCircleFilled(ImVec2(p.x - d, p.y), rb, izquierda, 16);
  };
  ImVec2 arribaIzq(c.x - w * 0.24f, c.y - h * 0.12f), arribaDer(c.x + w * 0.24f, c.y - h * 0.12f);
  ImVec2 abajoIzq(c.x - w * 0.11f, c.y + h * 0.20f), abajoDer(c.x + w * 0.11f, c.y + h * 0.20f);
  switch (estilo) {
    case EstiloControl::Xbox:  // stick arriba a la izquierda, botones de colores
      stick(arribaIzq);
      cruceta(abajoIzq);
      stick(abajoDer);
      botones(arribaDer, col(240, 190, 40), col(220, 60, 60), col(70, 180, 80), col(60, 120, 220));
      break;
    case EstiloControl::PlayStation:  // cruceta arriba, los dos sticks abajo
      cruceta(arribaIzq);
      stick(abajoIzq);
      stick(abajoDer);
      botones(arribaDer, col(60, 190, 150), col(225, 80, 90), col(90, 140, 230), col(220, 120, 190));
      dl->AddRectFilled(ImVec2(c.x - w * 0.07f, c.y - h * 0.34f), ImVec2(c.x + w * 0.07f, c.y - h * 0.08f), detalle,
                        h * 0.04f);  // panel táctil
      break;
    case EstiloControl::Nintendo:  // como el Pro Controller: botones del mismo color
      stick(arribaIzq);
      cruceta(abajoIzq);
      stick(abajoDer);
      botones(arribaDer, detalle, detalle, detalle, detalle);
      break;
    default:
      cruceta(arribaIzq);
      stick(abajoIzq);
      stick(abajoDer);
      botones(arribaDer, detalle, detalle, detalle, detalle);
      break;
  }
  if (!conectado) {  // tachado en rojo
    ImU32 rojo = col(230, 70, 80);
    dl->AddLine(ImVec2(c.x - w * 0.30f, c.y - h * 0.40f), ImVec2(c.x + w * 0.30f, c.y + h * 0.45f), rojo, w * 0.03f);
  }
}
}  // namespace

void dibujarAvisoControl(const AvisoControl& a, Tema& tema) {
  double t = ImGui::GetTime() - a.desde;
  if (a.texto.empty() || t < 0 || t > kDuracion) return;
  const ColoresTema& c = tema.config().colores;
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  float dpi = tema.escalaDpi();
  // entra deslizándose desde la derecha y se desvanece al final
  float entrada = (float)std::min(1.0, t / kEntrada);
  entrada = 1 - (1 - entrada) * (1 - entrada) * (1 - entrada);
  float alfa = (float)std::min(1.0, (kDuracion - t) / 0.4);
  float w = 250 * dpi, m = 16 * dpi;
  ImVec2 ts = ImGui::CalcTextSize(a.texto.c_str(), nullptr, false, w - 2 * m);
  float h = m + ts.y + 10 * dpi + w * 0.5f + m;
  float x = vp->Pos.x + vp->Size.x - w - 16 * dpi + (1 - entrada) * (w + 32 * dpi);
  ImVec2 pa(x, vp->Pos.y + 16 * dpi), pb(pa.x + w, pa.y + h);
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  ImVec4 panel = ImGui::ColorConvertU32ToFloat4(colorIm(c.panel));
  panel.w *= alfa;
  ImVec4 acento = ImGui::ColorConvertU32ToFloat4(colorIm(c.acento));
  acento.w *= alfa;
  dl->AddRectFilled(ImVec2(pa.x + 2, pa.y + 4), ImVec2(pb.x + 2, pb.y + 4), IM_COL32(0, 0, 0, (int)(70 * alfa)), 14 * dpi);
  dl->AddRectFilled(pa, pb, ImGui::GetColorU32(panel), 14 * dpi);
  dl->AddRect(pa, pb, ImGui::GetColorU32(acento), 14 * dpi, 0, 2 * dpi);
  ImVec4 texto = ImGui::ColorConvertU32ToFloat4(colorIm(c.texto));
  texto.w *= alfa;
  dl->AddText(nullptr, 0, ImVec2(pa.x + m, pa.y + m), ImGui::GetColorU32(texto), a.texto.c_str(), nullptr, w - 2 * m);
  ImVec2 centro((pa.x + pb.x) / 2, pa.y + m + ts.y + 10 * dpi + w * 0.25f);
  // Dibujo pixel art de Esteban para cada control (Tema/control-*.png); el genérico usa el de PS5
  const char* imagen = a.estilo == EstiloControl::Xbox       ? "control-xbox"
                       : a.estilo == EstiloControl::Nintendo ? "control-nintendo"
                                                             : "control-playstation";
  if (SDL_Texture* t = tema.imagen(imagen)) {
    float tw, th;
    SDL_GetTextureSize(t, &tw, &th);
    float iw = w * 0.70f, ih = iw * th / tw;
    ImVec2 ia(centro.x - iw / 2, centro.y - ih / 2), ib(centro.x + iw / 2, centro.y + ih / 2);
    ImU32 tinte = a.conectado ? IM_COL32(255, 255, 255, (int)(255 * alfa)) : IM_COL32(130, 130, 140, (int)(200 * alfa));
    dl->AddImage(refTextura(t), ia, ib, ImVec2(0, 0), ImVec2(1, 1), tinte);
    if (!a.conectado)
      dl->AddLine(ImVec2(ia.x, ia.y), ImVec2(ib.x, ib.y), IM_COL32(230, 70, 80, (int)(255 * alfa)), 5 * dpi);
  } else {
    dibujarControl(dl, centro, w * 0.72f, a.estilo, a.conectado, alfa);
  }
}
