#include "settings/Ajustes.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <fstream>

#include "json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

const std::vector<std::string> kNombresBotones = {"Arriba", "Abajo", "Izquierda", "Derecha", "A",
                                                  "B",      "L",     "R",         "Start",   "Select"};

const std::vector<std::string> kGruposControles = {"gameboy", "nes", "snes", "n64"};

const std::vector<std::string>& botonesDeGrupo(const std::string& grupo) {
  static const std::vector<std::string> nes = {"Arriba", "Abajo", "Izquierda", "Derecha",
                                               "A",      "B",     "Start",     "Select"};
  static const std::vector<std::string> snes = {"Arriba", "Abajo", "Izquierda", "Derecha", "A",     "B",
                                                "X",      "Y",     "L",         "R",       "Start", "Select"};
  static const std::vector<std::string> n64 = {
      "Stick Arriba", "Stick Abajo", "Stick Izquierda", "Stick Derecha", "A",       "B",
      "Z",            "L",           "R",               "Start",         "C Arriba", "C Abajo",
      "C Izquierda",  "C Derecha",   "Arriba",          "Abajo",         "Izquierda", "Derecha"};
  if (grupo == "nes") return nes;
  if (grupo == "snes") return snes;
  if (grupo == "n64") return n64;
  return kNombresBotones;
}

namespace {
void predeterminadosGrupo(Ajustes& a, const std::string& grupo) {
  if (grupo == "gameboy") {
    Ajustes d = ajustesPredeterminados();
    a.teclas = d.teclas;
    a.botonesControl = d.botonesControl;
    return;
  }
  std::map<std::string, int> t = {{"Select", SDL_SCANCODE_BACKSPACE}, {"Start", SDL_SCANCODE_RETURN},
                                  {"Arriba", SDL_SCANCODE_UP},        {"Abajo", SDL_SCANCODE_DOWN},
                                  {"Izquierda", SDL_SCANCODE_LEFT},   {"Derecha", SDL_SCANCODE_RIGHT},
                                  {"A", SDL_SCANCODE_X},              {"B", SDL_SCANCODE_Z}};
  std::map<std::string, int> c = {{"Select", SDL_GAMEPAD_BUTTON_BACK},          {"Start", SDL_GAMEPAD_BUTTON_START},
                                  {"Arriba", SDL_GAMEPAD_BUTTON_DPAD_UP},       {"Abajo", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                                  {"Izquierda", SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {"Derecha", SDL_GAMEPAD_BUTTON_DPAD_RIGHT}};
  if (grupo == "n64") {
    // Teclado: flechas = stick; IJKL = botones C; TFGH = cruceta. En el control, el stick
    // izquierdo y el derecho (botones C) funcionan solos; Z va en el gatillo izquierdo.
    a.teclasGrupos[grupo] = {{"Stick Arriba", SDL_SCANCODE_UP},      {"Stick Abajo", SDL_SCANCODE_DOWN},
                             {"Stick Izquierda", SDL_SCANCODE_LEFT}, {"Stick Derecha", SDL_SCANCODE_RIGHT},
                             {"A", SDL_SCANCODE_X},                  {"B", SDL_SCANCODE_Z},
                             {"Z", SDL_SCANCODE_A},                  {"L", SDL_SCANCODE_Q},
                             {"R", SDL_SCANCODE_W},                  {"Start", SDL_SCANCODE_RETURN},
                             {"C Arriba", SDL_SCANCODE_I},           {"C Abajo", SDL_SCANCODE_K},
                             {"C Izquierda", SDL_SCANCODE_J},        {"C Derecha", SDL_SCANCODE_L},
                             {"Arriba", SDL_SCANCODE_T},             {"Abajo", SDL_SCANCODE_G},
                             {"Izquierda", SDL_SCANCODE_F},          {"Derecha", SDL_SCANCODE_H}};
    a.controlGrupos[grupo] = {{"A", SDL_GAMEPAD_BUTTON_SOUTH},
                              {"B", SDL_GAMEPAD_BUTTON_WEST},
                              {"Z", kGatilloIzquierdo},
                              {"L", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
                              {"R", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
                              {"Start", SDL_GAMEPAD_BUTTON_START},
                              {"Arriba", SDL_GAMEPAD_BUTTON_DPAD_UP},
                              {"Abajo", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                              {"Izquierda", SDL_GAMEPAD_BUTTON_DPAD_LEFT},
                              {"Derecha", SDL_GAMEPAD_BUTTON_DPAD_RIGHT}};
    return;
  }
  if (grupo == "snes") {
    // En el control, cada botón va en la misma posición que en el control de Super Nintendo.
    t.insert({{"Y", SDL_SCANCODE_A}, {"X", SDL_SCANCODE_S}, {"L", SDL_SCANCODE_Q}, {"R", SDL_SCANCODE_W}});
    c.insert({{"B", SDL_GAMEPAD_BUTTON_SOUTH},
              {"A", SDL_GAMEPAD_BUTTON_EAST},
              {"Y", SDL_GAMEPAD_BUTTON_WEST},
              {"X", SDL_GAMEPAD_BUTTON_NORTH},
              {"L", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
              {"R", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}});
  } else {  // NES: como el Game Boy de siempre
    c.insert({{"A", SDL_GAMEPAD_BUTTON_SOUTH}, {"B", SDL_GAMEPAD_BUTTON_EAST}});
  }
  a.teclasGrupos[grupo] = t;
  a.controlGrupos[grupo] = c;
}
}  // namespace

const char* nombreGatillo(int codigo) {
  if (codigo == kGatilloIzquierdo) return "LT";
  if (codigo == kGatilloDerecho) return "RT";
  return nullptr;
}

void restaurarControles(Ajustes& a, const std::string& grupo) { predeterminadosGrupo(a, grupo); }

std::map<std::string, int>& teclasDe(Ajustes& a, const std::string& grupo) {
  return grupo == "gameboy" ? a.teclas : a.teclasGrupos[grupo];
}
std::map<std::string, int>& controlDe(Ajustes& a, const std::string& grupo) {
  return grupo == "gameboy" ? a.botonesControl : a.controlGrupos[grupo];
}
const std::map<std::string, int>& teclasDe(const Ajustes& a, const std::string& grupo) {
  static const std::map<std::string, int> vacio;
  if (grupo == "gameboy") return a.teclas;
  auto it = a.teclasGrupos.find(grupo);
  return it == a.teclasGrupos.end() ? vacio : it->second;
}
const std::map<std::string, int>& controlDe(const Ajustes& a, const std::string& grupo) {
  static const std::map<std::string, int> vacio;
  if (grupo == "gameboy") return a.botonesControl;
  auto it = a.controlGrupos.find(grupo);
  return it == a.controlGrupos.end() ? vacio : it->second;
}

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
  predeterminadosGrupo(a, "nes");
  predeterminadosGrupo(a, "snes");
  predeterminadosGrupo(a, "n64");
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
    a.musicaRepetir = j.value("musicaRepetir", a.musicaRepetir);
    a.sonidos = j.value("sonidos", a.sonidos);
    a.colorMarcos = j.value("colorMarcos", a.colorMarcos);
    a.colorMenus = j.value("colorMenus", a.colorMenus);
    if (j.contains("perfil") && j["perfil"].is_object()) {
      const auto& p = j["perfil"];
      a.perfil.id = p.value("id", std::string());
      a.perfil.nombre = p.value("nombre", std::string());
      a.perfil.avatar = p.value("avatar", 0);
      a.perfil.color = p.value("color", a.perfil.color);
    }
    a.idioma = j.value("idioma", a.idioma);
    a.fondoEnMovimiento = j.value("fondoEnMovimiento", a.fondoEnMovimiento);
    for (const auto& n : kNombresBotones) {
      if (j.contains("teclas") && j["teclas"].contains(n)) a.teclas[n] = j["teclas"][n].get<int>();
      if (j.contains("control") && j["control"].contains(n))
        a.botonesControl[n] = j["control"][n].get<int>();
    }
    for (const auto& g : kGruposControles) {
      if (g == "gameboy") continue;
      for (const auto& n : botonesDeGrupo(g)) {
        if (j.contains("teclasGrupos") && j["teclasGrupos"].contains(g) && j["teclasGrupos"][g].contains(n))
          a.teclasGrupos[g][n] = j["teclasGrupos"][g][n].get<int>();
        if (j.contains("controlGrupos") && j["controlGrupos"].contains(g) && j["controlGrupos"][g].contains(n))
          a.controlGrupos[g][n] = j["controlGrupos"][g][n].get<int>();
      }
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
  j["musicaRepetir"] = a.musicaRepetir;
  j["sonidos"] = a.sonidos;
  j["colorMarcos"] = a.colorMarcos;
  j["colorMenus"] = a.colorMenus;
  if (a.perfil.creado())
    j["perfil"] = {{"id", a.perfil.id}, {"nombre", a.perfil.nombre}, {"avatar", a.perfil.avatar},
                   {"color", a.perfil.color}};
  j["idioma"] = a.idioma;
  j["fondoEnMovimiento"] = a.fondoEnMovimiento;
  j["teclas"] = a.teclas;
  j["control"] = a.botonesControl;
  j["teclasGrupos"] = a.teclasGrupos;
  j["controlGrupos"] = a.controlGrupos;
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
