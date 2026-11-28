#include "doctest.h"
#include "util.h"
#include "core/Rom.h"
#include "miniz.h"

TEST_CASE("rom: GBA se detecta por cabecera") {
  std::string err;
  auto r = cargarRom(romPrueba("hello.gba"), err);
  REQUIRE(r);
  CHECK(r->consola == Consola::GBA);
  CHECK(r->crc32 != 0);
  CHECK(r->extension == "gba");
  CHECK(!r->titulo.empty());
}

TEST_CASE("rom: GB con título de cabecera") {
  CarpetaTemporal t;
  auto d = leerTodo(romPrueba("cpu_instrs.gb"));
  d[0x143] = 0x00;  // cpu_instrs trae bandera CGB; se quita para probar GB clásico
  escribirTodo(t.ruta / "dmg.gb", d);
  std::string err;
  auto r = cargarRom(t.ruta / "dmg.gb", err);
  REQUIRE(r);
  CHECK(r->consola == Consola::GB);
  CHECK(r->titulo == "CPU_INSTRS");
}

TEST_CASE("rom: bandera CGB marca GBC") {
  CarpetaTemporal t;
  auto d = leerTodo(romPrueba("cpu_instrs.gb"));
  d[0x143] = 0xC0;
  escribirTodo(t.ruta / "color.gb", d);
  std::string err;
  auto r = cargarRom(t.ruta / "color.gb", err);
  REQUIRE(r);
  CHECK(r->consola == Consola::GBC);
  CHECK(r->extension == "gbc");
}

TEST_CASE("rom: zip con juego dentro") {
  CarpetaTemporal t;
  auto d = leerTodo(romPrueba("hello.gba"));
  auto zip = (t.ruta / "juego.zip").u8string();
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zip.c_str(), "leeme.txt", "hola", 4, nullptr, 0, MZ_DEFAULT_COMPRESSION));
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zip.c_str(), "carpeta/hello.gba", d.data(), d.size(), nullptr, 0, MZ_DEFAULT_COMPRESSION));
  std::string err;
  auto r = cargarRom(fs::u8path(zip), err);
  auto o = cargarRom(romPrueba("hello.gba"), err);
  REQUIRE(r); REQUIRE(o);
  CHECK(r->crc32 == o->crc32);
  CHECK(r->consola == Consola::GBA);
}

TEST_CASE("rom: zip sin juego") {
  CarpetaTemporal t;
  auto zip = (t.ruta / "nada.zip").u8string();
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zip.c_str(), "leeme.txt", "hola", 4, nullptr, 0, MZ_DEFAULT_COMPRESSION));
  std::string err;
  CHECK_FALSE(cargarRom(fs::u8path(zip), err));
  CHECK(err == "El .zip no contiene ningún juego de GBA, GB, GBC, NES o SNES.");
}

TEST_CASE("rom: archivo que no es juego") {
  CarpetaTemporal t;
  std::string err;
  escribirTodo(t.ruta / "falso.gba", std::vector<uint8_t>(5000, 'x'));
  CHECK_FALSE(cargarRom(t.ruta / "falso.gba", err));
  CHECK(err == "Este archivo no parece ser un juego de GBA, GB, GBC, NES o SNES.");
  auto d = leerTodo(romPrueba("hello.gba")); d.resize(100);
  escribirTodo(t.ruta / "corto.gba", d);
  CHECK_FALSE(cargarRom(t.ruta / "corto.gba", err));
  CHECK(err == "Este archivo no parece ser un juego de GBA, GB, GBC, NES o SNES.");
}

TEST_CASE("rom: archivo inexistente") {
  std::string err;
  CHECK_FALSE(cargarRom("/no/existe.gba", err));
  CHECK(err == "No se pudo abrir el archivo.");
}

TEST_CASE("rom: ruta con acentos") {
  CarpetaTemporal t;
  fs::copy_file(romPrueba("hello.gba"), t.ruta / fs::u8path(u8"Pokémon ñ.gba"));
  std::string err;
  auto r = cargarRom(t.ruta / fs::u8path(u8"Pokémon ñ.gba"), err);
  CHECK(r);
}

TEST_CASE("rom: nombres de consola") {
  CHECK(std::string(nombreConsola(Consola::GBA)) == "Game Boy Advance");
  CHECK(std::string(nombreConsola(Consola::GBC)) == "Game Boy Color");
  CHECK(std::string(nombreConsola(Consola::GB)) == "Game Boy");
  CHECK(std::string(nombreConsola(Consola::NES)) == "NES");
  CHECK(std::string(nombreConsola(Consola::SNES)) == "Super Nintendo");
  CHECK(std::string(nombreConsola(Consola::N64)) == "Nintendo 64");
}

TEST_CASE("rom: archivo enorme se rechaza sin leerlo") {
  CarpetaTemporal t;
  { std::ofstream f(t.ruta / "video.gba", std::ios::binary); f.seekp(100ll * 1024 * 1024); f.put('x'); }
  std::string err;
  CHECK_FALSE(cargarRom(t.ruta / "video.gba", err));
  CHECK(err == "El archivo es demasiado grande para ser un juego.");
}

TEST_CASE("rom: zip con juego gigante se ignora") {
  CarpetaTemporal t;
  std::vector<uint8_t> grande(40u * 1024 * 1024, 0);
  auto zip = (t.ruta / "bomba.zip").u8string();
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zip.c_str(), "x.gba", grande.data(), grande.size(), nullptr, 0, MZ_BEST_SPEED));
  std::string err;
  CHECK_FALSE(cargarRom(fs::u8path(zip), err));
  CHECK(err == "El .zip no contiene ningún juego de GBA, GB, GBC, NES o SNES.");
}

TEST_CASE("rom: GBA exige instrucción de salto al inicio") {
  CarpetaTemporal t;
  std::vector<uint8_t> d(0x200, 0);
  d[0xB2] = 0x96;  // pasa la primera prueba pero no es un ROM
  escribirTodo(t.ruta / "falso.gba", d);
  std::string err;
  CHECK_FALSE(cargarRom(t.ruta / "falso.gba", err));
}

namespace {
std::vector<uint8_t> nesFalso() {
  std::vector<uint8_t> d(16 + 16384, 0xEA);
  const uint8_t cab[16] = {'N', 'E', 'S', 0x1A, 1, 0};
  std::copy(cab, cab + 16, d.begin());
  return d;
}

// SNES LoROM de 512 KB con cabecera interna válida en 0x7FC0.
std::vector<uint8_t> snesFalso() {
  std::vector<uint8_t> d(512 * 1024, 0);
  const char* t = "BIG NEMU PRUEBA      ";  // 21 caracteres
  std::copy(t, t + 21, d.begin() + 0x7FC0);
  d[0x7FD5] = 0x20;  // LoROM
  uint16_t suma = 0x1234;
  d[0x7FDC] = (uint8_t)(~suma & 0xFF);
  d[0x7FDD] = (uint8_t)(~suma >> 8);
  d[0x7FDE] = (uint8_t)(suma & 0xFF);
  d[0x7FDF] = (uint8_t)(suma >> 8);
  return d;
}
}  // namespace

TEST_CASE("rom: NES por cabecera iNES") {
  CarpetaTemporal t;
  escribirTodo(t.ruta / "Mi Juego.nes", nesFalso());
  std::string err;
  auto r = cargarRom(t.ruta / "Mi Juego.nes", err);
  REQUIRE_MESSAGE(r, err);
  CHECK(r->consola == Consola::NES);
  CHECK(r->extension == "nes");
  CHECK(r->titulo == "Mi Juego");
  CHECK(r->datos.size() == nesFalso().size());
}

TEST_CASE("rom: SNES LoROM .sfc con título de cabecera") {
  CarpetaTemporal t;
  escribirTodo(t.ruta / "x.sfc", snesFalso());
  std::string err;
  auto r = cargarRom(t.ruta / "x.sfc", err);
  REQUIRE_MESSAGE(r, err);
  CHECK(r->consola == Consola::SNES);
  CHECK(r->extension == "sfc");
  CHECK(r->titulo == "BIG NEMU PRUEBA");
}

TEST_CASE("rom: SNES .smc con 512 bytes de copiadora") {
  CarpetaTemporal t;
  auto d = snesFalso();
  d.insert(d.begin(), 512, 0);
  escribirTodo(t.ruta / "x.smc", d);
  std::string err;
  auto r = cargarRom(t.ruta / "x.smc", err);
  REQUIRE_MESSAGE(r, err);
  CHECK(r->consola == Consola::SNES);
  CHECK(r->titulo == "BIG NEMU PRUEBA");
  CHECK(r->datos.size() == d.size());  // los datos van intactos al núcleo
}

TEST_CASE("rom: .sfc sin cabecera válida se acepta por la extensión") {
  CarpetaTemporal t;
  escribirTodo(t.ruta / "Homebrew.sfc", std::vector<uint8_t>(256 * 1024, 0));
  std::string err;
  auto r = cargarRom(t.ruta / "Homebrew.sfc", err);
  REQUIRE_MESSAGE(r, err);
  CHECK(r->consola == Consola::SNES);
  CHECK(r->titulo == "Homebrew");
}

TEST_CASE("rom: zip con .nes y con .sfc dentro") {
  CarpetaTemporal t;
  auto n = nesFalso();
  auto s = snesFalso();
  auto zn = (t.ruta / "nes.zip").u8string(), zs = (t.ruta / "snes.zip").u8string();
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zn.c_str(), "a/juego.nes", n.data(), n.size(), nullptr, 0, MZ_DEFAULT_COMPRESSION));
  REQUIRE(mz_zip_add_mem_to_archive_file_in_place(zs.c_str(), "juego.SFC", s.data(), s.size(), nullptr, 0, MZ_DEFAULT_COMPRESSION));
  std::string err;
  auto rn = cargarRom(fs::u8path(zn), err);
  auto rs = cargarRom(fs::u8path(zs), err);
  REQUIRE(rn); REQUIRE(rs);
  CHECK(rn->consola == Consola::NES);
  CHECK(rs->consola == Consola::SNES);
  CHECK(rs->extension == "sfc");
}
