#pragma once
#include <filesystem>

class Biblioteca;
class ListaMusica;
struct Ajustes;

// La primera vez que abre el programa agrega los juegos (.gb/.gbc/.gba) y las
// canciones (Musica/*.mp3) que vienen incluidos. Si la persona los quita después,
// no vuelven a aparecer. Devuelve true si agregó algo.
bool agregarIncluidos(const std::filesystem::path& carpetaIncluidos, Biblioteca& b, ListaMusica& m, Ajustes& a);
