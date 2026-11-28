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
  std::string carpeta;   // carpeta personalizada; vacío = sin carpeta
};

enum class Orden { Recientes, Nombre };

class Biblioteca {
 public:
  explicit Biblioteca(std::filesystem::path datos);
  struct ResultadoAgregar { bool ok; std::string mensaje; };
  ResultadoAgregar agregar(const std::filesystem::path& archivo);
  void eliminar(const std::string& id);
  void marcarJugado(const std::string& id);
  // Juegos cuyo título contiene "filtro"; si se da "consola" o "carpeta", solo los de esa.
  std::vector<Juego> listar(const std::string& filtro, Orden orden,
                            std::optional<Consola> consola = std::nullopt,
                            std::optional<std::string> carpeta = std::nullopt) const;
  // Carpetas personalizadas para ordenar los juegos (cada juego en una o en ninguna).
  ResultadoAgregar crearCarpeta(const std::string& nombre);
  ResultadoAgregar renombrarCarpeta(const std::string& vieja, const std::string& nueva);
  bool borrarCarpeta(const std::string& nombre);  // sus juegos quedan sin carpeta
  bool moverACarpeta(const std::string& id, const std::string& carpeta);  // "" = sacar
  const std::vector<std::string>& carpetas() const { return carpetas_; }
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
  std::vector<std::string> carpetas_;
  // Revisa un nombre nuevo de carpeta; devuelve el nombre limpio o el error en "error".
  std::string nombreValido(const std::string& nombre, const std::string& ignorar, std::string& error) const;
  std::map<std::string, std::filesystem::path> portadas_;  // id -> archivo
};
