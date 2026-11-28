#include "emu/Nucleos.h"

const char* archivoNucleo(Consola c) {
  switch (c) {
    case Consola::NES: return "fceumm_libretro";
    case Consola::SNES: return "snes9x_libretro";
    case Consola::N64: return "mupen64plus_next_libretro";
    default: return "mgba_libretro";
  }
}

const char* nombreLibreriaAndroid(Consola c) {
  switch (c) {
    case Consola::NES: return "libfceumm_libretro.so";
    case Consola::SNES: return "libsnes9x_libretro.so";
    case Consola::N64: return "libmupen64plus_next_libretro.so";
    default: return "libmgba_libretro.so";
  }
}

std::filesystem::path rutaNucleo(const std::filesystem::path& carpeta, Consola c) {
#if defined(__ANDROID__)
  (void)carpeta;
  return nombreLibreriaAndroid(c);  // el sistema la encuentra dentro del APK
#elif defined(_WIN32)
  const char* ext = ".dll";
#elif defined(__APPLE__)
  const char* ext = ".dylib";
#else
  const char* ext = ".so";
#endif
#if !defined(__ANDROID__)
  return carpeta / (std::string(archivoNucleo(c)) + ext);
#endif
}
