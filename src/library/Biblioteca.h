#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <map>
#include <string>
#include <vector>

#include "core/Rom.h"

struct Juego {
  std::string id;        // crc32 en hex, 8 dígitos
  std::string titulo;
  Consola consola;
  std::string archivo;   // relativo a Datos/Juegos/
  int64_t agregado = 0;  // segundos Unix
  int64_t ultimaVez = 0; // 0 = nunca
};

enum class Orden { Recientes, Nombre };

class Biblioteca {
 public:
  explicit Biblioteca(std::filesystem::path datos);
  struct ResultadoAgregar { bool ok; std::string mensaje; };
  ResultadoAgregar agregar(const std::filesystem::path& archivo);
  void eliminar(const std::string& id);
  void marcarJugado(const std::string& id);
  // Juegos cuyo título contiene "filtro"; si se da "consola", solo los de esa consola.
  std::vector<Juego> listar(const std::string& filtro, Orden orden,
                            std::optional<Consola> consola = std::nullopt) const;
  const Juego* buscar(const std::string& id) const;
  std::filesystem::path rutaRom(const Juego&) const;
  std::filesystem::path rutaPartida(const Juego&) const;
  std::filesystem::path rutaEstado(const Juego&, int espacio) const;
  // Portadas (Datos/Portadas/<id>.png o .jpg)
  ResultadoAgregar ponerPortada(const std::string& id, const std::filesystem::path& imagen);
  void quitarPortada(const std::string& id);
  std::filesystem::path rutaPortada(const Juego&) const;  // vacía si no tiene
  const std::filesystem::path& carpetaDatos() const { return datos_; }
  // Prueba real de escritura en la carpeta de datos.
  bool sePuedeEscribir() const;

 private:
  void cargar();
  void guardar() const;
  std::filesystem::path datos_;
  std::vector<Juego> juegos_;
  std::map<std::string, std::filesystem::path> portadas_;  // id -> archivo
};
