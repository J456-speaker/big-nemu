#include "settings/Ajustes.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <fstream>

#include "json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

const std::vector<std::string> kNombresBotones = {"Arriba", "Abajo", "Izquierda", "Derecha", "A",
                                                  "B",      "L",     "R",         "Start",   "Select"};

Ajustes ajustesPredeterminados() {
  Ajustes a;
  a.teclas = {{"A", SDL_SCANCODE_X},           {"B", SDL_SCANCODE_Z},
              {"Select", SDL_SCANCODE_BACKSPACE}, {"Start", SDL_SCANCODE_RETURN},
              {"Arriba", SDL_SCANCODE_UP},      {"Abajo", SDL_SCANCODE_DOWN},
              {"Izquierda", SDL_SCANCODE_LEFT}, {"Derecha", SDL_SCANCODE_RIGHT},
              {"L", SDL_SCANCODE_A},            {"R", SDL_SCANCODE_S}};
  a.botonesControl = {{"A", SDL_GAMEPAD_BUTTON_SOUTH},
                      {"B", SDL_GAMEPAD_BUTTON_EAST},
                      {"Select", SDL_GAMEPAD_BUTTON_BACK},
                      {"Start", SDL_GAMEPAD_BUTTON_START},
                      {"Arriba", SDL_GAMEPAD_BUTTON_DPAD_UP},
                      {"Abajo", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                      {"Izquierda", SDL_GAMEPAD_BUTTON_DPAD_LEFT},
                      {"Derecha", SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
                      {"L", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
                      {"R", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}};
  return a;
}

Ajustes cargarAjustes(const fs::path& datos) {
  Ajustes a = ajustesPredeterminados();
  std::ifstream f(datos / "ajustes.json");
  if (!f) return a;
  try {
    json j = json::parse(f);
    a.volumen = std::clamp(j.value("volumen", a.volumen), 0, 100);
    a.escala = std::clamp(j.value("escala", a.escala), 0, 6);
    if (a.escala == 1) a.escala = 0;
    a.pantallaCompleta = j.value("pantallaCompleta", a.pantallaCompleta);
    a.suavizado = j.value("suavizado", a.suavizado);
    a.fondo = j.value("fondo", a.fondo);
    a.musicaActiva = j.value("musicaActiva", a.musicaActiva);
    a.volumenMusica = std::clamp(j.value("volumenMusica", a.volumenMusica), 0, 100);
    a.cancion = j.value("cancion", a.cancion);
    a.incluidosAgregados = j.value("incluidosAgregados", a.incluidosAgregados);
    a.musicaIncluida = j.value("musicaIncluida", a.musicaIncluida);
    a.idioma = j.value("idioma", a.idioma);
    a.fondoEnMovimiento = j.value("fondoEnMovimiento", a.fondoEnMovimiento);
    for (const auto& n : kNombresBotones) {
      if (j.contains("teclas") && j["teclas"].contains(n)) a.teclas[n] = j["teclas"][n].get<int>();
      if (j.contains("control") && j["control"].contains(n))
        a.botonesControl[n] = j["control"][n].get<int>();
    }
  } catch (...) {
    return ajustesPredeterminados();
  }
  return a;
}

void guardarAjustes(const fs::path& datos, const Ajustes& a) {
  json j;
  j["volumen"] = a.volumen;
  j["escala"] = a.escala;
  j["pantallaCompleta"] = a.pantallaCompleta;
  j["suavizado"] = a.suavizado;
  j["fondo"] = a.fondo;
  j["musicaActiva"] = a.musicaActiva;
  j["volumenMusica"] = a.volumenMusica;
  j["cancion"] = a.cancion;
  j["incluidosAgregados"] = a.incluidosAgregados;
  j["musicaIncluida"] = a.musicaIncluida;
  j["idioma"] = a.idioma;
  j["fondoEnMovimiento"] = a.fondoEnMovimiento;
  j["teclas"] = a.teclas;
  j["control"] = a.botonesControl;
  std::error_code ec;
  fs::create_directories(datos, ec);
  fs::path tmp = datos / "ajustes.json.tmp";
  {
    std::ofstream f(tmp, std::ios::trunc);
    f << j.dump(2);
    if (!f) return;
  }
  fs::rename(tmp, datos / "ajustes.json", ec);
}
