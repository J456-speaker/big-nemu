#include "core/Perfil.h"

#include <random>

namespace {
// Largo en bytes de la letra UTF-8 que empieza con este byte.
size_t largoLetra(unsigned char c) {
  if (c < 0x80) return 1;
  if ((c >> 5) == 0x6) return 2;
  if ((c >> 4) == 0xE) return 3;
  if ((c >> 3) == 0x1E) return 4;
  return 1;
}

std::string recortar(const std::string& s) {
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
}  // namespace

std::string nuevoIdPerfil() {
  std::random_device rd;
  std::mt19937_64 gen(((uint64_t)rd() << 32) ^ rd());
  static const char* kHex = "0123456789abcdef";
  std::string id;
  for (int i = 0; i < 32; ++i) id += kHex[gen() & 0xF];
  return id;
}

std::string inicialPerfil(const std::string& nombre) {
  std::string s = recortar(nombre);
  if (s.empty()) return "?";
  unsigned char c = (unsigned char)s[0];
  if (c < 0x80) return std::string(1, (char)(c >= 'a' && c <= 'z' ? c - 32 : c));
  size_t n = largoLetra(c);
  std::string letra = s.substr(0, n);
  // Latín-1 en dos bytes (á, é, ñ...): las minúsculas están 0x20 después de las mayúsculas
  if (n == 2 && c == 0xC3) {
    unsigned char d = (unsigned char)letra[1];
    if (d >= 0xA0 && d <= 0xBE && d != 0xB7) letra[1] = (char)(d - 0x20);
  }
  return letra;
}

std::string limpiarNombrePerfil(const std::string& nombre) {
  std::string s = recortar(nombre), r;
  size_t letras = 0;
  for (size_t i = 0; i < s.size() && letras < kMaxNombrePerfil; ++letras) {
    size_t n = largoLetra((unsigned char)s[i]);
    r += s.substr(i, n);
    i += n;
  }
  return recortar(r);
}
