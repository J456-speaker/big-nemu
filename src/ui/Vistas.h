#pragma once
#include <array>
#include <string>

#include "library/Biblioteca.h"
#include "settings/Ajustes.h"
#include "ui/Tema.h"

// ---- Biblioteca ----
struct AccionBiblioteca {
  enum Tipo { Nada, Jugar, Agregar, Eliminar, AbrirAjustes, CambiarFondo } tipo = Nada;
  std::string id;
};

struct EstadoVistaBiblioteca {
  char filtro[128] = "";
  Orden orden = Orden::Recientes;
  std::string mensaje;
  double mensajeHasta = 0;
  std::string confirmarEliminar;  // id del juego a confirmar
  std::string seleccionado;       // id elegido con el mouse
  std::string conFoco;            // id con foco del teclado/control (para el sonido)
  bool enfocarAlAbrir = true;     // dar foco a la rejilla al mostrar la biblioteca
  bool enfocarTarjeta = false;    // pendiente: poner el foco en la tarjeta elegida
  void avisar(const std::string& m, double ahora) { mensaje = m; mensajeHasta = ahora + 4.0; }
};

AccionBiblioteca dibujarBiblioteca(const Biblioteca& b, EstadoVistaBiblioteca& e, Tema& tema);

// ---- Pausa ----
enum class AccionPausa { Nada, Continuar, Guardar, Cargar, Reiniciar, Salir };
AccionPausa dibujarPausa(const std::string& titulo, int& espacio, const std::array<bool, 4>& ocupado, Tema& tema);

// ---- Ajustes ----
struct EstadoVistaAjustes {
  std::string esperandoTecla;    // botón que espera una tecla nueva
  std::string esperandoControl;  // botón que espera un botón del control nuevo
  int teclaCapturada = -1;       // lo llena la app con la siguiente tecla
  int botonCapturado = -1;       // lo llena la app con el siguiente botón del control
};
// Devuelve true cuando la persona cierra la ventana de ajustes.
bool dibujarAjustes(Ajustes& a, EstadoVistaAjustes& e, Tema& tema);
