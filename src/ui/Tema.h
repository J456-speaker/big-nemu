#pragma once
#include <SDL3/SDL.h>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "core/Fondos.h"
#include "settings/TemaConfig.h"

// Arte del programa. Lee las imágenes, sonidos, fuente y colores de la carpeta
// Tema/. Cualquier pieza que falte se reemplaza por el arte provisional.
class Tema {
 public:
  ~Tema();
  // Libera texturas y audio. Debe llamarse antes de destruir el renderer y de SDL_Quit.
  void liberar();
  void cargar(SDL_Renderer* renderer, const std::filesystem::path& carpeta, float escalaDpi,
              const std::filesystem::path& carpetaFondosPropios);
  SDL_Texture* imagen(const std::string& nombre) const;  // nullptr si falta ("fondo" = cuadro actual)
  // Fondos: los del tema (Tema/Fondos) y los propios (Datos/Fondos), en PNG, JPG o GIF animado.
  // Solo el fondo elegido se mantiene cargado en memoria.
  size_t cantidadFondos() const { return lista_.size(); }
  void recargarFondos();
  void elegirFondo(const std::string& nombre);
  std::string nombreFondo() const;
  std::vector<std::string> nombresFondos() const;
  bool fondoEsPropio(const std::string& nombre) const;
  bool fondoAnimado() const { return cuadros_.size() > 1; }
  // "Fondo en movimiento": acercamiento lento con desplazamiento y partículas de luz.
  void fijarMovimiento(bool m) { movimiento_ = m; }
  // Dibuja el fondo elegido (con su animación) cubriendo el rectángulo.
  void dibujarFondo(ImDrawList* dl, ImVec2 a, ImVec2 b) const;
  const ConfigTema& config() const { return config_; }
  void sonar(const std::string& nombre);
  // Paquetes de efectos de sonido: "" = los del tema (Clásico), una carpeta de Tema/Sonidos,
  // o kMisSonidos = los .wav de Datos/Sonidos (lo que falte sale del Clásico).
  static constexpr const char* kMisSonidos = "*mios";
  std::vector<std::string> paquetesSonido() const;
  void elegirSonidos(const std::string& paquete, const std::filesystem::path& carpetaMios);
  const std::string& paqueteSonido() const { return paquete_; }
  // Colores propios (0xRRGGBBAA; 0 = los del tema) para los marcos de las tarjetas y carpetas
  // y para el fondo de los mini menús.
  void fijarColoresPropios(uint32_t marcos, uint32_t menus) { colorMarcos_ = marcos; colorMenus_ = menus; }
  uint32_t colorMarcos() const { return colorMarcos_; }
  uint32_t colorMenus() const { return colorMenus_; }
  void volumenSonidos(float v) { volumen_ = v; }
  float escalaDpi() const { return dpi_; }
  // Portadas de juegos (PNG/JPG), cargadas la primera vez que se piden.
  SDL_Texture* portada(const std::filesystem::path& ruta);
  void olvidarPortada(const std::filesystem::path& ruta);

 private:
  struct Sonido {
    SDL_AudioSpec spec{};
    std::vector<uint8_t> datos;
  };
  ConfigTema config_;
  std::map<std::string, SDL_Texture*> imagenes_;
  void cargarFondoActual();
  void liberarFondo();
  std::filesystem::path carpetaTema_, carpetaPropios_;
  std::vector<FondoInfo> lista_;
  size_t fondoActual_ = 0;
  std::vector<SDL_Texture*> cuadros_;  // 1 cuadro, o varios si es un GIF animado
  std::vector<int> msCuadros_;
  int msTotal_ = 0;
  bool movimiento_ = true;
  std::map<std::string, Sonido> sonidos_;
  std::string paquete_;
  uint32_t colorMarcos_ = 0, colorMenus_ = 0;
  void cargarSonidos(const std::filesystem::path& carpeta, bool soloFaltantes);
  SDL_AudioStream* streamSonido_ = nullptr;
  SDL_AudioSpec specStream_{};
  float volumen_ = 1.0f;
  SDL_Renderer* renderer_ = nullptr;
  std::map<std::string, SDL_Texture*> portadas_;
  float dpi_ = 1.0f;
};

void aplicarTema(const Tema& tema);

// Utilidades de dibujo compartidas por las vistas.
ImU32 colorIm(uint32_t rrggbbaa);
ImVec4 colorVec(uint32_t rrggbbaa);
ImTextureRef refTextura(SDL_Texture* t);
// Dibuja la textura cubriendo el rectángulo (recorta lo que sobre, sin deformar).
void dibujarCubriendo(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte = IM_COL32_WHITE);
// Dibuja la textura en "nueve partes": las esquinas conservan su forma y el centro
// se estira. borde = tamaño de la esquina en la imagen; destino = tamaño en pantalla.
void dibujarNueveCortes(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, float borde, float destino);
// Dibuja la textura dentro del rectángulo manteniendo proporción.
// Rectángulo donde dibujarContenido pone la imagen (ajustada sin recortar y centrada).
void rectContenido(SDL_Texture* t, ImVec2 a, ImVec2 b, ImVec2& ca, ImVec2& cb);
void dibujarContenido(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte = IM_COL32_WHITE);
