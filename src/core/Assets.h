#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Android: el arte (Tema) y lo incluido van dentro del APK. Al arrancar se copian a una carpeta
// normal para que el resto del programa los use como en la PC. Solo se copian cuando cambia
// "version" (se guarda en destino/.version). Devuelve cuántos archivos copió.
int copiarAssets(const std::vector<std::string>& lista,
                 const std::function<std::optional<std::vector<uint8_t>>(const std::string&)>& leer,
                 const std::filesystem::path& destino, const std::string& version);
