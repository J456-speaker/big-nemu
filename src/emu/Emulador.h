#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "core/Rom.h"

enum Boton : uint16_t {
  A = 1 << 0, B = 1 << 1, Select = 1 << 2, Start = 1 << 3,
  Derecha = 1 << 4, Izquierda = 1 << 5, Arriba = 1 << 6, Abajo = 1 << 7,
  R = 1 << 8, L = 1 << 9,
};

struct mCore;
struct blip_t;

// Envoltura de un núcleo de mGBA. La imagen está en SDL_PIXELFORMAT_XBGR8888.
class Emulador {
 public:
  static std::unique_ptr<Emulador> abrir(const RomCargada& rom, const std::filesystem::path& rutaSav,
                                         int frecuenciaAudio, std::string& error);
  ~Emulador();
  Emulador(const Emulador&) = delete;
  Emulador& operator=(const Emulador&) = delete;

  void ejecutarCuadro(uint16_t botones);
  const uint32_t* imagen() const { return imagen_.data(); }
  int ancho() const { return ancho_; }
  int alto() const { return alto_; }
  // Copia hasta maxCuadros cuadros estéreo intercalados; devuelve cuántos copió.
  size_t leerAudio(int16_t* destino, size_t maxCuadros);
  bool guardarEstado(const std::filesystem::path& ruta);
  bool cargarEstado(const std::filesystem::path& ruta);
  void reiniciar();
  void guardarPartida();
  double cuadrosPorSegundo() const;

 private:
  Emulador() = default;
  mCore* core_ = nullptr;
  std::vector<uint8_t> rom_;
  std::vector<uint32_t> imagen_;
  int ancho_ = 0, alto_ = 0;
  blip_t* izq_ = nullptr;
  blip_t* der_ = nullptr;
};
