#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Nombres de los botones de la consola, en el orden en que se muestran.
extern const std::vector<std::string> kNombresBotones;

struct Ajustes {
  int volumen = 80;            // 0..100
  int escala = 0;              // 0 = ajustar a la ventana, 2..6 = entero
  bool pantallaCompleta = false;
  bool suavizado = false;
  std::string fondo;
  bool musicaActiva = true;
  int volumenMusica = 60;      // 0..100
  std::string cancion;         // última canción (sin extensión)
  bool incluidosAgregados = false;
  int musicaIncluida = 0;  // versión de la música incluida que ya se agregó (2 = Big Nemu - Plaza)
  std::string idioma = "es";       // "es" o "en"
  bool fondoEnMovimiento = true;   // acercamiento lento y partículas sobre el fondo  // ya se agregaron el juego y la canción de fábrica           // nombre del fondo elegido (sin extensión)
  std::map<std::string, int> teclas;          // botón -> SDL_Scancode
  std::map<std::string, int> botonesControl;  // botón -> SDL_GamepadButton
};

Ajustes ajustesPredeterminados();
Ajustes cargarAjustes(const std::filesystem::path& datos);
void guardarAjustes(const std::filesystem::path& datos, const Ajustes& a);
