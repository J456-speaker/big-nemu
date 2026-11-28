#include "emu/Nucleos.h"

const char* archivoNucleo(Consola c) {
  switch (c) {
    case Consola::NES: return "fceumm_libretro";
    case Consola::SNES: return "snes9x_libretro";
    case Consola::N64: return "mupen64plus_next_libretro";
    default: return "mgba_libretro";
  }
}

std::filesystem::path rutaNucleo(const std::filesystem::path& carpeta, Consola c) {
#if defined(_WIN32)
  const char* ext = ".dll";
#elif defined(__APPLE__)
  const char* ext = ".dylib";
#else
  const char* ext = ".so";
#endif
  return carpeta / (std::string(archivoNucleo(c)) + ext);
}
