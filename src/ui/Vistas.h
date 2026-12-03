#pragma once
#include "core/Rom.h"
#include "emu/Nucleo.h"
#include <array>
#include <string>
#include <vector>

#include "core/Idioma.h"
#include "library/Biblioteca.h"
#include "settings/Ajustes.h"
#include "ui/Tema.h"

// ---- Biblioteca ----
struct AccionBiblioteca {
  enum Tipo {
    Nada, Jugar, Agregar, Eliminar, AbrirAjustes, ElegirFondo, AgregarFondo, QuitarFondo, MovimientoFondo,
    JuegosGratis, CambiarIdioma, PonerPortada, QuitarPortada, AgregarMusica, MusicaPausar, MusicaSiguiente, MusicaElegir, MusicaQuitar, MusicaVolumen, MusicaModo, CerrarPrograma,
    CrearCarpeta, RenombrarCarpeta, BorrarCarpeta, MoverACarpeta, GuardarPerfil, BorrarPerfil
  } tipo = Nada;
  std::string id;
  std::string texto;  // carpetas: nombre nuevo o carpeta de destino
  Perfil perfil;      // GuardarPerfil: el perfil editado
};

struct EstadoVistaBiblioteca {
  Perfil perfil;                  // el perfil actual (lo pone App)
  Perfil borradorPerfil;          // lo que se está editando en el mini menú
  char nombrePerfil[96] = "";
  bool abrirPerfil = false;       // para las capturas de prueba
  char filtro[128] = "";
  Orden orden = Orden::Recientes;
  int consola = 0;  // filtro: 0 = todas, 1 GB, 2 GBC, 3 GBA, 4 NES, 5 SNES
  std::string carpeta;            // carpeta que se está viendo ("" = todos los juegos)
  bool tactil = false;            // celular: tocar el juego elegido lo abre; mantener presionado abre su menú
  // Ventana para escribir el nombre de una carpeta: nueva (renombrando vacío) o para renombrar
  bool pedirNombreCarpeta = false;
  std::string renombrando;
  std::string moverAlCrear;       // juego que irá a la carpeta nueva al crearla
  char nombreCarpeta[64] = "";
  std::string errorCarpeta;
  std::string mensaje;
  double mensajeHasta = 0;
  std::string confirmarEliminar;  // id del juego a confirmar
  std::string seleccionado;       // id elegido con el mouse
  std::string conFoco;            // id con foco del teclado/control (para el sonido)
  bool enfocarAlAbrir = true;     // dar foco a la rejilla al mostrar la biblioteca
  bool enfocarTarjeta = false;    // pendiente: poner el foco en la tarjeta elegida
  bool fondoEnMovimiento = true;  // lo refleja la casilla del menú "Fondo"
  void avisar(const std::string& m, double ahora) { mensaje = m; mensajeHasta = ahora + 4.0; }
};

// Lo que la biblioteca muestra del reproductor de música.
struct InfoMusica {
  std::vector<std::string> canciones;
  std::string actual;
  bool sonando = false;
  int volumen = 60;  // el menú puede cambiarlo (acción MusicaVolumen)
  bool repetir = false;  // true: repite la canción; false: lista de reproducción
};

// ---- Controles táctiles (celular) ----
#include "input/Tactil.h"
void dibujarCapaTactil(const std::vector<BotonTactil>& botones, uint32_t apretados, ImVec2 pausa, float radioPausa,
                       Tema& tema);

void dibujarAviso(const EstadoVistaBiblioteca& e, Tema& tema);

// Aviso de control conectado/desconectado, arriba a la derecha con el dibujo del control.
#include "input/Controles.h"
struct AvisoControl {
  std::string texto;
  EstiloControl estilo = EstiloControl::Generico;
  bool conectado = true;
  double desde = -100;
};
void dibujarAvisoControl(const AvisoControl& a, Tema& tema);
AccionBiblioteca dibujarBiblioteca(const Biblioteca& b, EstadoVistaBiblioteca& e, Tema& tema, InfoMusica& musica);

// ---- Pausa ----
enum class AccionPausa { Nada, Continuar, Guardar, Cargar, Reiniciar, Salir };
AccionPausa dibujarPausa(const std::string& titulo, int& espacio, const std::array<bool, 4>& ocupado, Tema& tema);

// ---- Ajustes ----
struct EstadoVistaAjustes {
  std::string esperandoTecla;    // botón que espera una tecla nueva
  std::string esperandoControl;  // botón que espera un botón del control nuevo
  int grupoControles = 0;        // índice en kGruposControles que se está editando
  int teclaCapturada = -1;       // lo llena la app con la siguiente tecla
  int botonCapturado = -1;       // lo llena la app con el siguiente botón del control
  std::string carpetaDatos;      // para la pestaña "Acerca de"
  bool pedirImportar = false;
  std::vector<std::pair<Consola, InfoNucleo>> nucleos;  // núcleos encontrados, para "Acerca de"
  bool abrirAcercaDe = false;
  bool abrirControles = false;
  bool abrirPersonalizar = false;   // para las capturas de prueba
  bool pedirMisSonidos = false;     // la persona tocó "Abrir carpeta de mis sonidos"
  int colorEditando = 0;            // 0 = marcos, 1 = mini menús   // para las capturas de prueba    // para las capturas de prueba    // la persona tocó "Traer juegos de una versión anterior"
};
// Devuelve true cuando la persona cierra la ventana de ajustes.
bool dibujarAjustes(Ajustes& a, EstadoVistaAjustes& e, Tema& tema);
