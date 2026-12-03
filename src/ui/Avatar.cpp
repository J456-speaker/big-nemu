#include "ui/Avatar.h"

#include <cmath>
#include <vector>

#include "ui/Tema.h"

namespace {
constexpr float kPi = 3.14159265f;

ImVec2 en(ImVec2 c, float r, float x, float y) { return ImVec2(c.x + x * r, c.y + y * r); }  // x, y en [-1, 1]
}  // namespace

void dibujarAvatar(ImDrawList* dl, ImVec2 c, float r, int avatar, uint32_t color, const std::string& nombre) {
  const ImU32 blanco = IM_COL32(255, 255, 255, 240);
  if (avatar < 0) {  // sin perfil: silueta
    dl->AddCircleFilled(c, r, IM_COL32(70, 64, 100, 255), 48);
    dl->AddCircleFilled(en(c, r, 0, -0.25f), r * 0.3f, IM_COL32(190, 185, 215, 255), 32);
    dl->PathArcTo(en(c, r, 0, 0.72f), r * 0.6f, kPi, 2 * kPi, 24);
    dl->PathFillConvex(IM_COL32(190, 185, 215, 255));
    return;
  }
  const ImU32 fondo = colorIm(color | 0xFF);
  dl->AddCircleFilled(c, r, fondo, 48);
  dl->AddCircle(c, r, IM_COL32(255, 255, 255, 70), 48, std::max(1.f, r * 0.06f));
  switch (avatar) {
    case 1: {  // estrella
      std::vector<ImVec2> p;
      for (int i = 0; i < 10; ++i) {
        float a = -kPi / 2 + i * kPi / 5, rr = (i % 2 ? 0.27f : 0.62f);
        p.push_back(en(c, r, std::cos(a) * rr, std::sin(a) * rr + 0.04f));
      }
      dl->AddConcavePolyFilled(p.data(), (int)p.size(), blanco);
      break;
    }
    case 2: {  // corazón
      std::vector<ImVec2> p;
      for (int i = 0; i < 48; ++i) {
        float t = i * 2 * kPi / 48, s = std::sin(t);
        float x = 16 * s * s * s, y = -(13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t));
        p.push_back(en(c, r, x / 30.f, y / 30.f + 0.05f));
      }
      dl->AddConcavePolyFilled(p.data(), (int)p.size(), blanco);
      break;
    }
    case 3: {  // rayo
      ImVec2 p[] = {en(c, r, 0.12f, -0.62f), en(c, r, -0.32f, 0.08f), en(c, r, -0.02f, 0.08f),
                    en(c, r, -0.14f, 0.62f), en(c, r, 0.34f, -0.1f), en(c, r, 0.04f, -0.1f)};
      dl->AddConcavePolyFilled(p, 6, blanco);
      break;
    }
    case 4:  // luna
      dl->AddCircleFilled(c, r * 0.52f, blanco, 40);
      dl->AddCircleFilled(en(c, r, 0.26f, -0.18f), r * 0.44f, fondo, 40);
      break;
    case 5:  // nota musical
      dl->AddEllipseFilled(en(c, r, -0.14f, 0.36f), ImVec2(r * 0.22f, r * 0.16f), blanco, -0.4f, 24);
      dl->AddRectFilled(en(c, r, 0.03f, -0.52f), en(c, r, 0.12f, 0.36f), blanco);
      dl->AddQuadFilled(en(c, r, 0.03f, -0.52f), en(c, r, 0.4f, -0.3f), en(c, r, 0.4f, -0.14f), en(c, r, 0.12f, -0.34f),
                        blanco);
      break;
    case 6: {  // control
      dl->AddRectFilled(en(c, r, -0.6f, -0.3f), en(c, r, 0.6f, 0.32f), blanco, r * 0.22f);
      float g = r * 0.07f;
      ImVec2 d = en(c, r, -0.3f, 0.01f);
      dl->AddRectFilled(ImVec2(d.x - g * 2.6f, d.y - g), ImVec2(d.x + g * 2.6f, d.y + g), fondo);
      dl->AddRectFilled(ImVec2(d.x - g, d.y - g * 2.6f), ImVec2(d.x + g, d.y + g * 2.6f), fondo);
      dl->AddCircleFilled(en(c, r, 0.24f, 0.07f), r * 0.09f, fondo, 16);
      dl->AddCircleFilled(en(c, r, 0.4f, -0.07f), r * 0.09f, fondo, 16);
      break;
    }
    default: {  // inicial del nombre
      std::string ini = inicialPerfil(nombre);
      ImFont* f = ImGui::GetFont();
      float tam = r * 1.15f;
      ImVec2 ts = f->CalcTextSizeA(tam, 1e9f, 0, ini.c_str());
      dl->AddText(f, tam, ImVec2(c.x - ts.x / 2, c.y - ts.y / 2), blanco, ini.c_str());
      break;
    }
  }
}
