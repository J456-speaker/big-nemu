#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/Rom.h"

// Botones del mando virtual de libretro (RetroPad). Cada uno es el bit 1 << RETRO_DEVICE_ID_JOYPAD_*.
enum Boton : uint32_t {
  B = 1u << 0, Y = 1u << 1, Select = 1u << 2, Start = 1u << 3,
  Arriba = 1u << 4, Abajo = 1u << 5, Izquierda = 1u << 6, Derecha = 1u << 7,
  A = 1u << 8, X = 1u << 9, L = 1u << 10, R = 1u << 11,
  L2 = 1u << 12, R2 = 1u << 13, L3 = 1u << 14, R3 = 1u << 15,
};

struct InfoNucleo {
  std::string nombre;
  std::string version;
};

// Nombre y versión de un núcleo sin abrir ningún juego; vacío si no se puede cargar.
std::optional<InfoNucleo> leerInfoNucleo(const std::filesystem::path& libreria);

struct NucleoInterno;

// Un núcleo libretro cargado con un juego. Solo puede haber uno abierto a la vez.
// La imagen siempre está en SDL_PIXELFORMAT_XBGR8888.
class Nucleo {
 public:
  static std::unique_ptr<Nucleo> abrir(const std::filesystem::path& libreria, const RomCargada& rom,
                                       const std::filesystem::path& rutaSav, std::string& error);
  ~Nucleo();  // guarda la partida y descarga el núcleo
  Nucleo(const Nucleo&) = delete;
  Nucleo& operator=(const Nucleo&) = delete;

  void ejecutarCuadro(uint32_t botones);  // botones del jugador 1
  // Multijugador local: botones de los jugadores 2 a 4 (puerto 1 a 3), para el próximo cuadro.
  void fijarBotonesJugador(unsigned puerto, uint32_t botones);
  uint32_t botonesJugador(unsigned puerto) const;
  // Sticks analógicos (N64): izquierdo y derecho, de -32767 a 32767 (Y positivo = abajo).
  void fijarEjes(int16_t izqX, int16_t izqY, int16_t derX, int16_t derY);
  void fijarEjes(unsigned puerto, int16_t izqX, int16_t izqY, int16_t derX, int16_t derY);
  // stick 0 = izquierdo, 1 = derecho; eje 0 = X, 1 = Y
  int16_t eje(int stick, int eje, unsigned puerto = 0) const;
  // Cuántas veces el núcleo preguntó por el control de ese puerto (para las pruebas).
  unsigned consultasJugador(unsigned puerto) const;
  const uint32_t* imagen() const;
  int ancho() const;
  int alto() const;
  // Copia hasta maxCuadros cuadros estéreo intercalados; devuelve cuántos copió.
  size_t leerAudio(int16_t* destino, size_t maxCuadros);
  int frecuenciaAudio() const;
  double cuadrosPorSegundo() const;
  bool guardarEstado(const std::filesystem::path& ruta);
  bool cargarEstado(const std::filesystem::path& ruta);
  void reiniciar();
  void guardarPartida();
  InfoNucleo info() const;

 private:
  Nucleo();
  std::unique_ptr<NucleoInterno> d_;
};
