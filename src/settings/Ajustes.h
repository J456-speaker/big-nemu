#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "core/Perfil.h"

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
  int musicaIncluida = 0;
  bool musicaRepetir = false;  // true: repite la canción; false: lista de reproducción  // versión de la música incluida que ya se agregó (2 = Big Nemu - Plaza)
  std::string idioma = "es";       // "es" o "en"
  bool fondoEnMovimiento = true;   // acercamiento lento y partículas sobre el fondo  // ya se agregaron el juego y la canción de fábrica           // nombre del fondo elegido (sin extensión)
  std::string sonidos;              // paquete de efectos de sonido ("" = Clásico)
  uint32_t colorMarcos = 0;         // 0xRRGGBBAA; 0 = el color del tema
  uint32_t colorMenus = 0;
  Perfil perfil;                    // perfil local de Big Nemu
  std::map<std::string, int> teclas;          // Game Boy: botón -> SDL_Scancode
  std::map<std::string, int> botonesControl;  // Game Boy: botón -> SDL_GamepadButton
  // Las demás consolas ("nes", "snes"): grupo -> botón -> tecla / botón del control
  std::map<std::string, std::map<std::string, int>> teclasGrupos;
  std::map<std::string, std::map<std::string, int>> controlGrupos;
};

// Gatillos del control (son ejes en SDL): se guardan con estos números en lugar de un botón.
constexpr int kGatilloIzquierdo = 1000;
constexpr int kGatilloDerecho = 1001;
const char* nombreGatillo(int codigo);  // "LT", "RT" o nullptr

// Grupos de controles: "gameboy" (GB, GBC y GBA), "nes", "snes" y "n64".
extern const std::vector<std::string> kGruposControles;
// Botones de un grupo, en el orden en que se muestran.
const std::vector<std::string>& botonesDeGrupo(const std::string& grupo);
std::map<std::string, int>& teclasDe(Ajustes& a, const std::string& grupo);
std::map<std::string, int>& controlDe(Ajustes& a, const std::string& grupo);
const std::map<std::string, int>& teclasDe(const Ajustes& a, const std::string& grupo);
const std::map<std::string, int>& controlDe(const Ajustes& a, const std::string& grupo);
// Vuelve a los valores de fábrica solo los controles de un grupo.
void restaurarControles(Ajustes& a, const std::string& grupo);

Ajustes ajustesPredeterminados();
Ajustes cargarAjustes(const std::filesystem::path& datos);
void guardarAjustes(const std::filesystem::path& datos, const Ajustes& a);
