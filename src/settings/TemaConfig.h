#pragma once
#include <cstdint>
#include <filesystem>

// Colores en formato 0xRRGGBBAA.
struct ColoresTema {
  uint32_t texto = 0xF2F0F7FF;
  uint32_t textoSecundario = 0x9A96A8FF;
  uint32_t acento = 0x8B6CFFFF;
  uint32_t boton = 0x2C2838FF;
  uint32_t botonEncima = 0x3D3750FF;
  uint32_t panel = 0x1B1924F2;
};

struct ConfigTema {
  ColoresTema colores;
  bool pixelado = false;
  int tamFuente = 18;
};

ConfigTema leerConfigTema(const std::filesystem::path& archivoJson);
