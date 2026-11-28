#include "doctest.h"
#include "core/Info.h"
#include <map>

TEST_CASE("info: muestra versión, núcleos encontrados y consolas") {
  std::map<std::string, std::string> i;
  std::vector<std::pair<Consola, InfoNucleo>> nucleos = {
      {Consola::GBA, {"mGBA", "0.10.5"}}, {Consola::NES, {"FCEUmm", "fb919fb"}}, {Consola::SNES, {"Snes9x", "1.63"}}};
  for (const auto& [k, v] : infoPrograma(nucleos)) i[k] = v;
  CHECK(i["Programa"] == "Big Nemu");
  CHECK(i["Versión"] == "2.8");
  CHECK(i[u8"Núcleo GB / GBC / GBA"] == "mGBA 0.10.5");
  CHECK(i[u8"Núcleo NES"] == "FCEUmm fb919fb");
  CHECK(i[u8"Núcleo SNES"] == "Snes9x 1.63");
  CHECK(i[u8"Núcleo N64"] == u8"Mupen64Plus-Next (llega en la versión 3)");
  CHECK(i["Consolas"] == "Game Boy, Game Boy Color, Game Boy Advance, NES y Super Nintendo");
  CHECK(i["Formatos"] == ".gba, .gb, .gbc, .nes, .sfc, .smc y .zip");
  CHECK(i["SDL"].rfind("3.", 0) == 0);
  CHECK(!i["Sistema"].empty());
  CHECK(!i[u8"Compilado"].empty());
}

TEST_CASE("info: un núcleo que falta se marca como no encontrado") {
  std::map<std::string, std::string> i;
  for (const auto& [k, v] : infoPrograma({{Consola::GBA, {"mGBA", "0.10.5"}}})) i[k] = v;
  CHECK(i[u8"Núcleo SNES"] == "no encontrado");
  CHECK(i[u8"Núcleo NES"] == "no encontrado");
}

TEST_CASE("info: url de carpeta con espacios y acentos") {
  CHECK(urlDeArchivo(u8"/Users/esteban/Library/Application Support/Game Boy Ultra Advance/") ==
        "file:///Users/esteban/Library/Application%20Support/Game%20Boy%20Ultra%20Advance/");
  CHECK(urlDeArchivo(u8"C:\\Users\\Esteban Ramírez\\Datos") == "file:///C:/Users/Esteban%20Ram%C3%ADrez/Datos");
}
