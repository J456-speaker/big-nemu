#pragma once
#include <SDL3/SDL.h>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "settings/TemaConfig.h"

// Arte del programa. Lee las imágenes, sonidos, fuente y colores de la carpeta
// Tema/. Cualquier pieza que falte se reemplaza por el arte provisional.
class Tema {
 public:
  ~Tema();
  // Libera texturas y audio. Debe llamarse antes de destruir el renderer y de SDL_Quit.
  void liberar();
  void cargar(SDL_Renderer* renderer, const std::filesystem::path& carpeta, float escalaDpi);
  SDL_Texture* imagen(const std::string& nombre) const;  // nullptr si falta
  const ConfigTema& config() const { return config_; }
  void sonar(const std::string& nombre);
  void volumenSonidos(float v) { volumen_ = v; }
  float escalaDpi() const { return dpi_; }

 private:
  struct Sonido {
    SDL_AudioSpec spec{};
    std::vector<uint8_t> datos;
  };
  ConfigTema config_;
  std::map<std::string, SDL_Texture*> imagenes_;
  std::map<std::string, Sonido> sonidos_;
  SDL_AudioStream* streamSonido_ = nullptr;
  SDL_AudioSpec specStream_{};
  float volumen_ = 1.0f;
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
void dibujarContenido(ImDrawList* dl, SDL_Texture* t, ImVec2 a, ImVec2 b, ImU32 tinte = IM_COL32_WHITE);
