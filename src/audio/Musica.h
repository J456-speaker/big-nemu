#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

// Canciones del usuario, copiadas en <datos>/Musica.
class ListaMusica {
 public:
  explicit ListaMusica(std::filesystem::path datos);
  struct Resultado { bool ok; std::string mensaje; };
  Resultado agregar(const std::filesystem::path& mp3);
  void quitar(const std::string& nombre);  // nombre = archivo sin extensión
  std::vector<std::string> canciones() const;  // orden alfabético (sin acentos ni mayúsculas)
  std::filesystem::path ruta(const std::string& nombre) const;
  // Canción que sigue a "nombre" (da la vuelta); la primera si no está; "" si no hay.
  std::string siguiente(const std::string& nombre) const;

 private:
  std::filesystem::path carpeta_;
};

// Qué canción suena cuando termina "actual": en modo lista, la siguiente (da la vuelta);
// en modo repetir, la misma. Si "actual" ya no está, la primera.
std::string cancionAlTerminar(const ListaMusica& lista, const std::string& actual, bool repetir);

// Decodifica un .mp3 completo en memoria y entrega muestras float intercaladas.
class CancionMp3 {
 public:
  static std::unique_ptr<CancionMp3> abrir(const std::filesystem::path& ruta);
  ~CancionMp3();
  int frecuencia() const;
  int canales() const;
  size_t leer(float* destino, size_t maxCuadros);  // 0 = terminó

 private:
  CancionMp3() = default;
  std::vector<uint8_t> bytes_;
  struct Decodificador;
  std::unique_ptr<Decodificador> dec_;
};
