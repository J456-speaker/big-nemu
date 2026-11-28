#include "doctest.h"
#include "util.h"
#include "core/Assets.h"
#include <map>

TEST_CASE("assets: copia la lista la primera vez y no repite con la misma versión") {
  CarpetaTemporal t;
  std::map<std::string, std::vector<uint8_t>> apk = {{"Tema/logo.png", {1, 2}}, {"Incluidos/Musica/a.mp3", {3}}};
  int lecturas = 0;
  auto leer = [&](const std::string& r) -> std::optional<std::vector<uint8_t>> {
    ++lecturas;
    auto it = apk.find(r);
    if (it == apk.end()) return std::nullopt;
    return it->second;
  };
  std::vector<std::string> lista = {"Tema/logo.png", "Incluidos/Musica/a.mp3"};
  CHECK(copiarAssets(lista, leer, t.ruta, "3.1") == 2);
  CHECK(leerTodo(t.ruta / "Tema" / "logo.png") == std::vector<uint8_t>{1, 2});
  CHECK(leerTodo(t.ruta / "Incluidos" / "Musica" / "a.mp3") == std::vector<uint8_t>{3});
  lecturas = 0;
  CHECK(copiarAssets(lista, leer, t.ruta, "3.1") == 0);
  CHECK(lecturas == 0);  // misma versión: ni siquiera lee

  apk["Tema/logo.png"] = {9};
  CHECK(copiarAssets(lista, leer, t.ruta, "3.2") == 2);  // versión nueva: reemplaza el arte
  CHECK(leerTodo(t.ruta / "Tema" / "logo.png") == std::vector<uint8_t>{9});
}

TEST_CASE("assets: un archivo que no se puede leer no frena a los demás") {
  CarpetaTemporal t;
  auto leer = [&](const std::string& r) -> std::optional<std::vector<uint8_t>> {
    if (r == "Tema/roto.png") return std::nullopt;
    return std::vector<uint8_t>{7};
  };
  CHECK(copiarAssets({"Tema/roto.png", "Tema/bien.png", ""}, leer, t.ruta, "1") == 1);
  CHECK(fs::exists(t.ruta / "Tema" / "bien.png"));
}
