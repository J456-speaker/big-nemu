#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// Fondos: los que trae el tema (Tema/Fondos) y los que agrega la persona (Datos/Fondos).
struct FondoInfo {
  std::filesystem::path ruta;
  bool propio = false;  // agregado por la persona (se puede quitar)
};

// Lista ordenada por nombre (sin acentos ni mayúsculas). Acepta .png, .jpg, .jpeg y .gif.
// Si el tema no tiene carpeta Fondos usa Tema/fondo.png.
std::vector<FondoInfo> listarTodosLosFondos(const std::filesystem::path& carpetaTema,
                                            const std::filesystem::path& carpetaPropios);

struct ResultadoFondo { bool ok; std::string mensaje; std::string nombre; };
// Copia una imagen (PNG/JPG/GIF) a la carpeta de fondos propios.
ResultadoFondo agregarFondoPropio(const std::filesystem::path& carpetaPropios, const std::filesystem::path& imagen);
void quitarFondoPropio(const std::filesystem::path& carpetaPropios, const std::string& nombre);

// Cuadros de un GIF animado en RGBA, con la duración de cada uno en milisegundos.
struct CuadroGif {
  std::vector<uint8_t> rgba;
  int ms = 100;
};
bool decodificarGif(const std::vector<uint8_t>& bytes, int& ancho, int& alto, std::vector<CuadroGif>& cuadros);

// Curva de las transiciones: 0 al empezar, 1 al terminar, con frenado suave al final.
double progresoTransicion(double segundos, double duracion);

// Mueve la carpeta de datos de un nombre viejo al nuevo si la nueva aún no existe.
bool migrarCarpetaDatos(const std::filesystem::path& vieja, const std::filesystem::path& nueva);
