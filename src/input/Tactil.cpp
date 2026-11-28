#include "input/Tactil.h"

#include <algorithm>
#include <cmath>

#include "emu/Nucleo.h"

namespace {
bool sePisan(const BotonTactil& a, const BotonTactil& b) {
  float dx = a.cx - b.cx, dy = a.cy - b.cy;
  return dx * dx + dy * dy < (a.radio + b.radio) * (a.radio + b.radio);
}
}  // namespace

std::vector<BotonTactil> distribucionTactil(Consola c, float w, float h, float dpi) {
  float rb = std::min(30.f * dpi, std::min(w, h) * 0.085f);  // botón normal, del tamaño de un dedo
  float rc = rb * 2.6f;                                      // cruceta
  float rs = rb * 0.7f;                                      // Start, Select y gatillos
  float m = rb * 0.6f;                                       // margen al borde
  std::vector<BotonTactil> v;

  BotonTactil cruceta{"Cruceta", m + rc, h - m - rc, rc, 0};
  v.push_back(cruceta);
  float arribaGrupos = cruceta.cy - rc;  // borde de arriba de la cruceta y los botones

  if (c == Consola::SNES) {  // rombo como el control de Super Nintendo
    float d = rb * 2.2f, fx = w - m - d - rb, fy = h - m - d - rb;
    v.push_back({"X", fx, fy - d, rb, Boton::X});
    v.push_back({"A", fx + d, fy, rb, Boton::A});
    v.push_back({"B", fx, fy + d, rb, Boton::B});
    v.push_back({"Y", fx - d, fy, rb, Boton::Y});
    arribaGrupos = std::min(arribaGrupos, fy - d - rb);
  } else {  // A arriba a la derecha y B abajo a la izquierda, como en Game Boy y NES
    BotonTactil a{"A", w - m - rb, h - m - rb * 2.4f, rb, Boton::A};
    BotonTactil b{"B", a.cx - rb * 2.3f, h - m - rb, rb, Boton::B};
    v.push_back(a);
    v.push_back(b);
    arribaGrupos = std::min(arribaGrupos, a.cy - rb);
  }

  bool vertical = h > w;
  bool gatillos = c == Consola::GBA || c == Consola::SNES;
  float yFila = arribaGrupos - m - rs;  // fila encima de los grupos (en vertical)
  if (gatillos) {
    float y = vertical ? yFila : m + rs;
    v.push_back({"L", m + rs * 1.4f, y, rs * 1.4f, Boton::L});
    v.push_back({"R", w - m - rs * 1.4f, y, rs * 1.4f, Boton::R});
    if (vertical) v[v.size() - 2].cy = v.back().cy = y - rs * 0.4f;  // el gatillo es más grande
  }

  // Start y Select abajo al centro; si chocan con la cruceta o los botones, suben a la fila de arriba.
  BotonTactil select{"Select", w / 2 - rs * 1.5f, h - m - rs, rs, Boton::Select};
  BotonTactil start{"Start", w / 2 + rs * 1.5f, h - m - rs, rs, Boton::Start};
  bool choca = false;
  for (const auto& b : v) choca = choca || sePisan(b, select) || sePisan(b, start);
  if (choca) select.cy = start.cy = yFila - (gatillos && vertical ? rs * 2.6f : 0);
  v.push_back(select);
  v.push_back(start);
  return v;
}

uint32_t botonesTactiles(const std::vector<BotonTactil>& botones, const std::vector<std::pair<float, float>>& dedos) {
  uint32_t r = 0;
  for (const auto& [x, y] : dedos) {
    for (const auto& b : botones) {
      float dx = x - b.cx, dy = y - b.cy, dist = std::sqrt(dx * dx + dy * dy);
      if (dist > b.radio * 1.15f) continue;
      if (b.nombre != "Cruceta") {
        r |= b.bits;
        continue;
      }
      if (dist < b.radio * 0.22f) continue;  // centro muerto
      // 8 direcciones: cada eje cuenta si pasa de sen(22,5°) del total
      if (dy < -0.38f * dist) r |= Boton::Arriba;
      if (dy > 0.38f * dist) r |= Boton::Abajo;
      if (dx < -0.38f * dist) r |= Boton::Izquierda;
      if (dx > 0.38f * dist) r |= Boton::Derecha;
    }
  }
  return r;
}
