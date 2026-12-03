#include "doctest.h"
#include "util.h"
#include "core/Perfil.h"
#include "settings/Ajustes.h"

TEST_CASE("perfil: de fábrica no hay perfil creado") {
  Ajustes a = ajustesPredeterminados();
  CHECK_FALSE(a.perfil.creado());
}

TEST_CASE("perfil: cada perfil recibe un identificador único de 32 letras hexadecimales") {
  std::string x = nuevoIdPerfil(), y = nuevoIdPerfil();
  CHECK(x.size() == 32);
  CHECK(x.find_first_not_of("0123456789abcdef") == std::string::npos);
  CHECK(x != y);
}

TEST_CASE("perfil: la inicial sale en mayúscula y respeta letras con tilde") {
  CHECK(inicialPerfil("esteban") == "E");
  CHECK(inicialPerfil("  ana") == "A");
  CHECK(inicialPerfil(u8"ñandú") == u8"Ñ");
  CHECK(inicialPerfil(u8"ángel") == u8"Á");
  CHECK(inicialPerfil("") == "?");
}

TEST_CASE("perfil: el nombre se limpia y se corta a 20 letras") {
  CHECK(limpiarNombrePerfil("  Luis  ") == "Luis");
  CHECK(limpiarNombrePerfil(u8"ÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑ") == u8"ÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑ");  // 20, sin partir una letra
}

TEST_CASE("perfil: se guarda y se lee con los ajustes") {
  CarpetaTemporal t;
  Ajustes a = ajustesPredeterminados();
  a.perfil.id = "0123456789abcdef0123456789abcdef";
  a.perfil.nombre = u8"Estéban";
  a.perfil.avatar = 3;
  a.perfil.color = 0x22AA88FFu;
  guardarAjustes(t.ruta, a);
  Ajustes b = cargarAjustes(t.ruta);
  CHECK(b.perfil.creado());
  CHECK(b.perfil.id == a.perfil.id);
  CHECK(b.perfil.nombre == a.perfil.nombre);
  CHECK(b.perfil.avatar == 3);
  CHECK(b.perfil.color == 0x22AA88FFu);
}
