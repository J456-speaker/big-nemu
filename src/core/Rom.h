#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

enum class Consola { GB, GBC, GBA, NES, SNES, N64 };
const char* nombreConsola(Consola c);

struct RomCargada {
  std::vector<uint8_t> datos;
  Consola consola;
  std::string titulo;
  std::string extension;
  uint32_t crc32;
};

std::optional<RomCargada> cargarRom(const std::filesystem::path& archivo, std::string& error);
