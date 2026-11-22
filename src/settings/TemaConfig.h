#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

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

// Imágenes de fondo: los .png de <tema>/Fondos en orden alfabético; si no hay,
// <tema>/fondo.png; si tampoco, ninguna.
std::vector<std::filesystem::path> listarFondos(const std::filesystem::path& carpetaTema);
// Posición del fondo con ese nombre (sin extensión); 0 si no está.
size_t indiceFondo(const std::vector<std::filesystem::path>& fondos, const std::string& nombre);
// Posición del fondo que sigue al de ese nombre, dando la vuelta al final.
size_t indiceSiguienteFondo(const std::vector<std::filesystem::path>& fondos, const std::string& nombre);
