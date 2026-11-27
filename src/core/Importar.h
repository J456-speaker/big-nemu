#pragma once
#include <filesystem>

class Biblioteca;
class ListaMusica;

struct ResultadoImportar {
  bool encontrado = false;  // la carpeta elegida tenía datos de una versión anterior
  int juegos = 0;           // juegos nuevos agregados a la biblioteca
  int partidas = 0;         // partidas y estados copiados
  int canciones = 0;        // canciones nuevas
};

// Trae los datos de una versión anterior (GBUA Emulator, Game Boy Ultra Advance o Big Nemu).
// "elegida" puede ser la carpeta del programa viejo o su carpeta Datos. Nunca reemplaza
// archivos que ya existan aquí, así una partida más nueva no se pierde.
ResultadoImportar importarDatosAnteriores(const std::filesystem::path& elegida, Biblioteca& b, ListaMusica& m);
