#include "doctest.h"
#include "core/Info.h"
#include <map>

TEST_CASE("info: muestra versión, núcleo y consolas") {
  std::map<std::string, std::string> i;
  for (const auto& [k, v] : infoPrograma()) i[k] = v;
  CHECK(i["Programa"] == "Game Boy Ultra Advance Emulator");
  CHECK(i["Versión"] == "2.2");
  CHECK(i[u8"Núcleo de emulación"] == "mGBA 0.10.5");
  CHECK(i["Consolas"] == "Game Boy, Game Boy Color y Game Boy Advance");
  CHECK(i["Formatos"] == ".gba, .gb, .gbc y .zip");
  CHECK(i["SDL"].rfind("3.", 0) == 0);
  CHECK(!i["Sistema"].empty());
  CHECK(!i[u8"Compilado"].empty());
}

TEST_CASE("info: url de carpeta con espacios y acentos") {
  CHECK(urlDeArchivo(u8"/Users/esteban/Library/Application Support/Game Boy Ultra Advance/") ==
        "file:///Users/esteban/Library/Application%20Support/Game%20Boy%20Ultra%20Advance/");
  CHECK(urlDeArchivo(u8"C:\\Users\\Esteban Ramírez\\Datos") == "file:///C:/Users/Esteban%20Ram%C3%ADrez/Datos");
}
