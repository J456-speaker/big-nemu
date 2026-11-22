#include "core/Texto.h"

#include <cctype>

// Minúsculas y sin acentos (Latín-1 en UTF-8) para buscar.
std::string normalizarTexto(const std::string& s) {
  static const char* kMapa =  // para U+00C0..U+00FF
      "aaaaaaaceeeeiiii"
      "dnooooo*ouuuuyps"
      "aaaaaaaceeeeiiii"
      "dnooooo/ouuuuypy";
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    unsigned char c = s[i];
    if (c == 0xC3 && i + 1 < s.size()) {
      unsigned char d = s[i + 1];
      if (d >= 0x80 && d <= 0xBF) {
        out.push_back(kMapa[d - 0x80]);
        ++i;
        continue;
      }
    }
    out.push_back((char)std::tolower(c));
  }
  return out;
}

