#pragma once
#include <cstdint>
#include <string>

// Perfil local de Big Nemu: se guarda solo en este aparato, sin contraseñas ni internet.
// El identificador queda listo para enlazarlo a un servidor si algún día existe.
struct Perfil {
  std::string id;              // 32 letras hexadecimales; vacío = sin perfil
  std::string nombre;
  int avatar = 0;              // 0 = inicial del nombre; 1..kAvatares-1 = un dibujo
  uint32_t color = 0x8B6CFFFF; // 0xRRGGBBAA
  bool creado() const { return !id.empty(); }
};

constexpr int kAvatares = 7;   // inicial, estrella, corazón, rayo, luna, nota, control
constexpr size_t kMaxNombrePerfil = 20;  // letras (no bytes)

std::string nuevoIdPerfil();
// Primera letra del nombre en mayúscula ("?" si no hay); entiende tildes y ñ.
std::string inicialPerfil(const std::string& nombre);
// Sin espacios a los lados y con un máximo de kMaxNombrePerfil letras.
std::string limpiarNombrePerfil(const std::string& nombre);
