#include "core/Idioma.h"

#include <cstring>
#include <string>
#include <unordered_map>

namespace {

Idioma gIdioma = Idioma::ES;

// Español -> inglés. La clave es el texto exacto que aparece en el código.
const std::unordered_map<std::string, const char*>& tabla() {
  static const std::unordered_map<std::string, const char*> t = {
      // Biblioteca
      {"Mis juegos", "My games"},
      {"Buscar...", "Search..."},
      {"Recientes", "Recent"},
      {"A - Z", "A - Z"},
      {"Agregar juegos", "Add games"},
      {"Música", "Music"},
      {"Fondo", "Background"},
      {"Ajustes", "Settings"},
      {"Elige un fondo", "Choose a background"},
      {"Jugar", "Play"},
      {"Eliminar", "Remove"},
      {"Portada", "Cover"},
      {"Poner portada...", "Set cover..."},
      {"Quitar portada", "Remove cover"},
      {"Quitar juego", "Remove game"},
      {"Quitar", "Remove"},
      {"Cancelar", "Cancel"},
      {"¿Quitar %s de la biblioteca?", "Remove %s from the library?"},
      {"Tus partidas guardadas se conservan.", "Your saved games are kept."},
      {"Ningún juego coincide con la búsqueda.", "No game matches your search."},
      {"Todavía no tienes juegos.", "You don't have any games yet."},
      {"Arrastra juegos (.gba, .gb, .gbc, .nes, .sfc, .z64) aquí o usa «Agregar juegos».",
       "Drag games (.gba, .gb, .gbc, .nes, .sfc, .z64) here or use \"Add games\"."},
      {"Descargar juegos gratis", "Download free games"},
      {"Juegos gratis", "Free games"},
      {"Abre Homebrew Hub: juegos gratis y legales hechos por fans para GB, GBC y GBA.",
       "Opens Homebrew Hub: free, legal fan-made games for GB, GBC and GBA."},
      {"Abriendo Homebrew Hub en tu navegador. Descarga el juego y arrástralo aquí.",
       "Opening Homebrew Hub in your browser. Download a game and drag it here."},
      {"Vuelve a la biblioteca para agregar juegos.", "Go back to the library to add games."},
      {"Juegos de GBA, GB, GBC, NES, SNES y N64", "GBA, GB, GBC, NES, SNES and N64 games"},
      {"Stick Arriba", "Stick up"},
      {"Stick Abajo", "Stick down"},
      {"Stick Izquierda", "Stick left"},
      {"Stick Derecha", "Stick right"},
      {"C Arriba", "C up"},
      {"C Abajo", "C down"},
      {"C Izquierda", "C left"},
      {"C Derecha", "C right"},
      {"Tu computadora no tiene OpenGL 3.3, que hace falta para los juegos de N64.",
       "Your computer doesn't have OpenGL 3.3, which N64 games need."},
      {"No se pudo iniciar el video para este juego.", "Couldn't start video for this game."},
      {"Todas", "All"},
      {"Cerrar Big Nemu", "Close Big Nemu"},
      {"Personalizar", "Customize"},
      {"Jugador", "Player"},
      {"Hola, ", "Hi, "},
      {"Crear mi perfil de Big Nemu", "Create my Big Nemu profile"},
      {"Mi perfil", "My profile"},
      {"Crea tu perfil", "Create your profile"},
      {"Nombre", "Name"},
      {"¿Cómo te llamas?", "What's your name?"},
      {"Avatar", "Avatar"},
      {"Color", "Color"},
      {"Toca para abrir la rueda de colores", "Click to open the color wheel"},
      {"Tu perfil se guarda solo en este aparato, sin contraseñas ni internet. Más adelante "
       "podrá servir para jugar en línea con Big Nemu.",
       "Your profile is saved only on this device, with no passwords and no internet. Later on it could be used "
       "to play online with Big Nemu."},
      {"Guardar", "Save"},
      {"Crear perfil", "Create profile"},
      {"Borrar perfil", "Delete profile"},
      {"Efectos de sonido", "Sound effects"},
      {"Los sonidos que hace Big Nemu al moverte por los menús.", "The sounds Big Nemu makes as you move through the menus."},
      {"Clásico", "Classic"},
      {"Retro", "Retro"},
      {"Suave", "Soft"},
      {"Burbujas", "Bubbles"},
      {"Campanitas", "Chimes"},
      {"Mis sonidos", "My sounds"},
      {"Pon tus propios archivos .wav en la carpeta Sonidos con estos nombres: mover, "
       "elegir, pausa, volver, agregado y error. Los que falten suenan como el Clásico.",
       "Put your own .wav files in the Sonidos folder with these names: mover, elegir, pausa, volver, agregado and "
       "error. Any missing ones sound like Classic."},
      {"Abrir carpeta de mis sonidos", "Open my sounds folder"},
      {"Colores", "Colors"},
      {"Elige el color de los marcos de los juegos y carpetas, y el de los mini menús.",
       "Choose the color of the game and folder frames, and of the mini menus."},
      {"Marcos", "Frames"},
      {"Mini menús", "Mini menus"},
      {"Restaurar", "Reset"},
      {"Vuelve al color del tema", "Back to the theme color"},
      {"¿Quieres cerrar Big Nemu?", "Do you want to close Big Nemu?"},
      {"Cerrar", "Close"},
      {"Recuperar tus juegos y partidas", "Recover your games and saves"},
      {"Big Nemu copia tus juegos, partidas guardadas, estados, portadas y canciones de "
       "GBUA Emulator o de una versión anterior. No borra ni reemplaza nada.",
       "Big Nemu copies your games, saves, save states, covers and songs from GBUA Emulator or an earlier "
       "version. Nothing is deleted or replaced."},
      {"Cómo hacerlo:", "How to do it:"},
      {"Si GBUA Emulator estaba en esta Mac, Big Nemu ya trajo todo solo al abrirse por "
       "primera vez. Solo necesitas esto si tus datos vienen de otra Mac o de una copia.",
       "If GBUA Emulator was on this Mac, Big Nemu already brought everything over the first time it opened. "
       "You only need this if your data comes from another Mac or a backup."},
      {"1. Toca «Elegir carpeta...».", "1. Click \"Choose folder...\"."},
      {"2. Busca la carpeta «GBUA Emulator» (en otra Mac está en Biblioteca > Application "
       "Support; en el Finder: Cmd + Mayús + G y escribe ~/Library/Application Support).",
       "2. Find the \"GBUA Emulator\" folder (on another Mac it is in Library > Application Support; in Finder: "
       "Cmd + Shift + G and type ~/Library/Application Support)."},
      {"3. Elígela y toca «Abrir». Listo.", "3. Select it and click \"Open\". Done."},
      {"1. Cierra GBUA Emulator si lo tienes abierto.", "1. Close GBUA Emulator if it is open."},
      {"2. Toca «Elegir carpeta...».", "2. Click \"Choose folder...\"."},
      {"3. Busca la carpeta donde tenías GBUA Emulator (la que tiene GBUAEmulator.exe y la "
       "carpeta Datos). Puedes elegir esa carpeta o la carpeta Datos de adentro.",
       "3. Find the folder where you had GBUA Emulator (the one with GBUAEmulator.exe and the Datos folder). "
       "You can pick that folder or the Datos folder inside it."},
      {"4. Toca «Seleccionar carpeta». Listo.", "4. Click \"Select folder\". Done."},
      {"Si un juego ya está en Big Nemu, se queda la partida de Big Nemu.",
       "If a game is already in Big Nemu, Big Nemu's save is kept."},
      {"Elegir carpeta...", "Choose folder..."},
      {"Modo: repetir canción", "Mode: repeat song"},
      {"Modo: lista de reproducción", "Mode: playlist"},
      {"Toca para cambiar de modo", "Click to switch mode"},
      {"La canción se va a repetir.", "The song will repeat."},
      {"Al terminar, sigue la próxima canción.", "When it ends, the next song plays."},
      {"El núcleo no pudo abrir este juego.", "The core couldn't open this game."},
      {"Ya hay un juego abierto.", "A game is already open."},
      {"No se pudo preparar el juego en la carpeta temporal.", "Couldn't prepare the game in the temporary folder."},
      {"Todos", "All games"},
      {"< Atrás", "< Back"},
      {"Abrir", "Open"},
      {"Mover %s", "Move %s"},
      {"Arrastra un juego a la carpeta, o clic derecho en el juego > «Mover a carpeta».",
       "Drag a game onto the folder, or right-click the game > \"Move to folder\"."},
      {"Crea una carpeta para ordenar tus juegos", "Create a folder to sort your games"},
      {"Clic derecho: renombrar o borrar", "Right-click: rename or delete"},
      {"Renombrar...", "Rename..."},
      {"Borrar carpeta", "Delete folder"},
      {"Nueva carpeta...", "New folder..."},
      {"Nueva carpeta", "New folder"},
      {"Renombrar carpeta", "Rename folder"},
      {"Nombre de la carpeta", "Folder name"},
      {"Mover a carpeta", "Move to folder"},
      {"Sacar de la carpeta", "Remove from folder"},
      {"Esta carpeta está vacía.", "This folder is empty."},
      {"Clic derecho en un juego > «Mover a carpeta» para traerlo aquí.",
       "Right-click a game > \"Move to folder\" to bring it here."},
      {"Escribe un nombre para la carpeta.", "Type a name for the folder."},
      {"Ya tienes una carpeta con ese nombre.", "You already have a folder with that name."},
      {"Esa carpeta ya no existe.", "That folder no longer exists."},
      {"Mostrar solo una consola", "Show only one console"},
      {"Imágenes PNG o JPG", "PNG or JPG images"},
      {"Idioma", "Language"},
      {"Fondo en movimiento", "Moving background"},
      {"Agregar fondo...", "Add background..."},
      {"Acerca el fondo despacio y agrega partículas de luz. Los GIF animados se mueven siempre.",
       "Slowly zooms the background and adds floating lights. Animated GIFs always move."},
      {"Imágenes PNG, JPG o GIF", "PNG, JPG or GIF images"},
      {"Fondo agregado.", "Background added."},
      {"Esa imagen no se puede usar. Elige un archivo PNG, JPG o GIF.", "That image can't be used. Choose a PNG, JPG or GIF file."},
      {"No se pudo copiar el fondo a la carpeta Datos.", "The background could not be copied to the Datos folder."},
      {"Selecciona un juego y vuelve a soltar la imagen para usarla de portada.",
       "Select a game and drop the image again to use it as its cover."},
      {"Cambiar idioma", "Change language"},
      // Música
      {"Agrega tus canciones .mp3 para escucharlas mientras eliges juego. "
       "También puedes arrastrarlas a la ventana.",
       "Add your .mp3 songs to listen while you pick a game. You can also drag them into the window."},
      {"Sonando:", "Playing:"},
      {"En pausa:", "Paused:"},
      {"Pausar", "Pause"},
      {"Reproducir", "Play"},
      {"Siguiente", "Next"},
      {"Volumen %d%%", "Volume %d%%"},
      {"Agregar canciones (.mp3)", "Add songs (.mp3)"},
      {"Canciones MP3", "MP3 songs"},
      // Pausa
      {"Pausa", "Paused"},
      {"Continuar", "Continue"},
      {"Espacio de guardado", "Save slot"},
      {" (vacío)", " (empty)"},
      {"Guardar estado", "Save state"},
      {"Cargar estado", "Load state"},
      {"Reiniciar", "Restart"},
      {"Volver a la biblioteca", "Back to library"},
      // Ajustes
      {"General", "General"},
      {"Controles", "Controls"},
      {"Acerca de", "About"},
      {"Volumen", "Volume"},
      {"Tamaño de la pantalla de juego", "Game screen size"},
      {"Ajustar a la ventana", "Fit to window"},
      {"Pantalla completa (F11)", "Fullscreen (F11)"},
      {"Suavizar la imagen del juego", "Smooth the game image"},
      {"Mientras juegas: Esc abre la pausa y mantener la barra espaciadora acelera el juego.",
       "While playing: Esc opens the pause menu and holding the space bar fast-forwards the game."},
      {"Botón", "Button"},
      {"Teclado", "Keyboard"},
      {"Control", "Controller"},
      {"Presiona una tecla...", "Press a key..."},
      {"Presiona un botón...", "Press a button..."},
      {"Restaurar predeterminados", "Restore defaults"},
      {"Listo", "Done"},
      {"Arriba", "Up"},
      {"Abajo", "Down"},
      {"Izquierda", "Left"},
      {"Derecha", "Right"},
      {"A (abajo)", "A (bottom)"},
      {"B (derecha)", "B (right)"},
      {"X (izquierda)", "X (left)"},
      {"Y (arriba)", "Y (top)"},
      {"Cruceta arriba", "D-pad up"},
      {"Cruceta abajo", "D-pad down"},
      {"Cruceta izquierda", "D-pad left"},
      {"Cruceta derecha", "D-pad right"},
      {"Stick izquierdo", "Left stick"},
      {"Stick derecho", "Right stick"},
      {"Otro botón", "Other button"},
      // Acerca de
      {"Programa", "Program"},
      {"Versión", "Version"},
      {"Núcleo GB / GBC / GBA", "GB / GBC / GBA core"},
      {"Núcleo NES", "NES core"},
      {"Game Boy, GBC y GBA", "Game Boy, GBC and GBA"},
      {"Consola", "Console"},
      {"Traer juegos de una versión anterior...", "Bring games from an earlier version..."},
      {"Elige la carpeta de GBUA Emulator (o su carpeta Datos) y se copian tus juegos, "
       "partidas, portadas y canciones. No se borra ni se reemplaza nada.",
       "Pick the GBUA Emulator folder (or its Datos folder) to copy your games, saves, covers and songs. "
       "Nothing is deleted or replaced."},
      {"Esa carpeta no tiene datos de una versión anterior. Elige la carpeta del programa viejo o su carpeta Datos.",
       "That folder has no data from an earlier version. Pick the old program's folder or its Datos folder."},
      {"control", "controller"},
      {"Núcleo SNES", "SNES core"},
      {"Núcleo N64", "N64 core"},
      {"Consolas", "Consoles"},
      {"Formatos", "Formats"},
      {"Sistema", "System"},
      {"Interfaz", "Interface"},
      {"Compilado", "Built"},
      {"Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo y Nintendo 64",
       "Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Nintendo 64"},
      {".gba, .gb, .gbc, .nes, .sfc, .smc, .z64, .v64, .n64 y .zip",
       ".gba, .gb, .gbc, .nes, .sfc, .smc, .z64, .v64, .n64 and .zip"},
      {"no encontrado", "not found"},
      {"No hace falta ninguno de Nintendo", "None from Nintendo is needed"},
      {"- (usa el stick)", "- (use the stick)"},
      {"Tus juegos y partidas se guardan en:", "Your games and saves are stored in:"},
      {"Abrir carpeta de datos", "Open data folder"},
      {"Sitio de mGBA", "mGBA website"},
      {"La emulación es obra de mGBA, de Vicki Pfau (endrift) y colaboradores, con licencia "
       "MPL 2.0. También usa SDL, Dear ImGui, miniz, dr_mp3, nlohmann/json y stb_image. "
       "El arte, los fondos y los sonidos son originales. Licencias completas en LICENCIAS.txt.",
       "Emulation is the work of mGBA, by Vicki Pfau (endrift) and contributors, licensed under "
       "MPL 2.0. It also uses SDL, Dear ImGui, miniz, dr_mp3, nlohmann/json and stb_image. "
       "The art, backgrounds and sounds are original. Full licenses in LICENCIAS.txt."},
      // Mensajes del núcleo
      {"No se pudo abrir el archivo.", "The file could not be opened."},
      {"El .zip no contiene ningún juego compatible.", "The .zip has no compatible game."},
      {"Este archivo no parece ser un juego compatible.",
       "This file doesn't look like a compatible game."},
      {"El archivo es demasiado grande para ser un juego.", "The file is too big to be a game."},
      {"Ese juego ya está en tu biblioteca.", "That game is already in your library."},
      {"No se pudo copiar el juego a la carpeta Datos.", "The game could not be copied to the Datos folder."},
      {"mGBA no pudo abrir este juego.", "mGBA could not open this game."},
      {"No se pudo crear el archivo de partida en la carpeta Datos.",
       "The save file could not be created in the Datos folder."},
      {"Ese archivo no es un .mp3 que se pueda reproducir.", "That file is not a playable .mp3."},
      {"No se pudo copiar la canción a la carpeta Datos.", "The song could not be copied to the Datos folder."},
      {"Portada guardada.", "Cover saved."},
      {"Esa imagen no se puede usar. Elige un archivo PNG o JPG.", "That image can't be used. Choose a PNG or JPG file."},
      {"No se pudo guardar la portada en la carpeta Datos.", "The cover could not be saved in the Datos folder."},
      // Avisos de la app
      {"No se puede guardar en la carpeta del programa, así que tus partidas no se guardarían.\n\n"
       "Mueve la carpeta del emulador a Documentos o al Escritorio y vuelve a abrirlo.",
       "The program can't save in its folder, so your games would not be saved.\n\n"
       "Move the emulator folder to Documents or the Desktop and open it again."},
      {"Parece que abriste el programa desde dentro del .zip.\n\n"
       "Así no se guardan tus juegos ni tus partidas. Haz clic derecho en el .zip, "
       "elige \"Extraer todo\" y abre el programa desde la carpeta extraída.",
       "It looks like you opened the program from inside the .zip.\n\n"
       "That way your games and saves are not kept. Right-click the .zip, choose "
       "\"Extract All\" and open the program from the extracted folder."},
  };
  return t;
}

// Prefijos de mensajes con un dato variable al final.
const std::pair<const char*, const char*> kPrefijos[] = {
    {"Agregado: ", "Added: "},
    {"Canción agregada: ", "Song added: "},
    {"Se quitó ", "Removed "},
    {"Control conectado: ", "Controller connected: "},
    {"Se borró la carpeta ", "Deleted folder "},
    {"No se encontró el núcleo ", "Core not found: "},
    {"Control desconectado: ", "Controller disconnected: "},
};

}  // namespace

void fijarIdioma(Idioma i) { gIdioma = i; }
Idioma idiomaActual() { return gIdioma; }
Idioma idiomaDeCodigo(const std::string& c) { return c == "en" ? Idioma::EN : Idioma::ES; }
const char* codigoDeIdioma(Idioma i) { return i == Idioma::EN ? "en" : "es"; }

const char* T(const char* es) {
  if (gIdioma == Idioma::ES || !es) return es;
  auto it = tabla().find(es);
  return it == tabla().end() ? es : it->second;
}

std::string Tm(const std::string& es) {
  if (gIdioma == Idioma::ES) return es;
  auto it = tabla().find(es);
  if (it != tabla().end()) return it->second;
  for (const auto& [p, en] : kPrefijos) {
    size_t n = std::strlen(p);
    if (es.compare(0, n, p) == 0) {
      std::string resto = es.substr(n);
      const std::string suf = " de la biblioteca.";
      if (resto.size() > suf.size() && resto.compare(resto.size() - suf.size(), suf.size(), suf) == 0)
        resto = resto.substr(0, resto.size() - suf.size()) + " from the library.";
      return en + resto;
    }
  }
  return es;
}

std::string resumenJuegos(int ok, int ya, int malos) {
  std::string m;
  if (gIdioma == Idioma::EN) {
    m = "Added " + std::to_string(ok) + (ok == 1 ? " game" : " games");
    if (ya) m += ", " + std::to_string(ya) + " already there";
    if (malos) m += ", " + std::to_string(malos) + (malos == 1 ? " was not a game" : " were not games");
  } else {
    m = std::string(ok == 1 ? "Se agregó " : "Se agregaron ") + std::to_string(ok) + (ok == 1 ? " juego" : " juegos");
    if (ya) m += ", " + std::to_string(ya) + (ya == 1 ? " ya estaba" : " ya estaban");
    if (malos) m += ", " + std::to_string(malos) + (malos == 1 ? " no era un juego" : " no eran juegos");
  }
  return m;
}

std::string resumenCanciones(int ok, int malas) {
  std::string m;
  if (gIdioma == Idioma::EN) {
    m = "Added " + std::to_string(ok) + (ok == 1 ? " song" : " songs");
    if (malas) m += ", " + std::to_string(malas) + (malas == 1 ? " was not an .mp3" : " were not .mp3");
  } else {
    m = std::string(ok == 1 ? "Se agregó " : "Se agregaron ") + std::to_string(ok) +
        (ok == 1 ? " canción" : " canciones");
    if (malas) m += ", " + std::to_string(malas) + (malas == 1 ? " no era .mp3" : " no eran .mp3");
  }
  return m;
}
