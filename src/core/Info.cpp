#include "core/Info.h"

#include <SDL3/SDL.h>

#include "version.h"

#include <cctype>

std::vector<std::pair<std::string, std::string>> infoPrograma(
    const std::vector<std::pair<Consola, InfoNucleo>>& nucleos) {
  auto nucleo = [&](std::initializer_list<Consola> cs) -> std::string {
    for (const auto& [c, i] : nucleos)
      for (Consola x : cs)
        if (c == x) return i.version.empty() ? i.nombre : i.nombre + " " + i.version;
    return "no encontrado";
  };
  int v = SDL_GetVersion();
  std::string sdl = std::to_string(SDL_VERSIONNUM_MAJOR(v)) + "." + std::to_string(SDL_VERSIONNUM_MINOR(v)) + "." +
                    std::to_string(SDL_VERSIONNUM_MICRO(v));
  std::string sistema = SDL_GetPlatform();
#if defined(__aarch64__) || defined(__arm64__)
  sistema += " (ARM 64 bits)";
#elif defined(__x86_64__) || defined(_M_X64)
  sistema += " (64 bits)";
#endif
  return {
      {"Programa", kNombre},
      {"Versión", kVersion},
      {u8"Núcleo GB / GBC / GBA", nucleo({Consola::GB, Consola::GBC, Consola::GBA})},
      {u8"Núcleo NES", nucleo({Consola::NES})},
      {u8"Núcleo SNES", nucleo({Consola::SNES})},
      {u8"Núcleo N64", u8"Mupen64Plus-Next (llega en la versión 3)"},
      {"Consolas", "Game Boy, Game Boy Color, Game Boy Advance, NES y Super Nintendo"},
      {"Formatos", ".gba, .gb, .gbc, .nes, .sfc, .smc y .zip"},
      {"BIOS", "Incluido en mGBA (no hace falta el de Nintendo)"},
      {"Sistema", sistema},
      {"SDL", sdl},
      {"Interfaz", "Dear ImGui 1.92.9"},
      {"Compilado", __DATE__},
  };
}

std::string urlDeArchivo(const std::string& ruta) {
  static const char* kHex = "0123456789ABCDEF";
  std::string url = "file://";
  if (!ruta.empty() && ruta[0] != '/') url += '/';
  for (unsigned char c : ruta) {
    if (c == '\\') c = '/';
    if (isalnum(c) || c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~') {
      url += (char)c;
    } else {
      url += '%';
      url += kHex[c >> 4];
      url += kHex[c & 15];
    }
  }
  return url;
}
