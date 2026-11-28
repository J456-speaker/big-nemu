#include "core/Rom.h"

#include <algorithm>
#include <cstring>
#include <fstream>

#include "miniz.h"

namespace fs = std::filesystem;

const char* nombreConsola(Consola c) {
  switch (c) {
    case Consola::GBA: return "Game Boy Advance";
    case Consola::GBC: return "Game Boy Color";
    case Consola::NES: return "NES";
    case Consola::SNES: return "Super Nintendo";
    case Consola::N64: return "Nintendo 64";
    default: return "Game Boy";
  }
}

namespace {

const char* kErrAbrir = "No se pudo abrir el archivo.";
const char* kErrZip = "El .zip no contiene ningún juego compatible.";
const char* kErrNoJuego = "Este archivo no parece ser un juego compatible.";
const char* kErrGrande = "El archivo es demasiado grande para ser un juego.";
// El juego más grande de GBA pesa 32 MB; un .zip con juego dentro no debería pasar de 64 MB.
constexpr uintmax_t kMaxArchivo = 64ull * 1024 * 1024;
constexpr uint64_t kMaxRom = 64ull * 1024 * 1024;  // los juegos de N64 llegan a 64 MB

std::string minusculas(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return s;
}

bool esExtensionDeJuego(const std::string& nombre) {
  auto n = minusculas(nombre);
  auto termina = [&](const char* e) {
    size_t l = std::strlen(e);
    return n.size() >= l && n.compare(n.size() - l, l, e) == 0;
  };
  return termina(".gba") || termina(".gbc") || termina(".gb") || termina(".nes") || termina(".sfc") ||
         termina(".smc") || termina(".z64") || termina(".v64") || termina(".n64");
}

// Orden de bytes de un juego de N64: 0 = z64, 1 = v64, 2 = n64; -1 si no es de N64.
int ordenN64(const std::vector<uint8_t>& d) {
  if (d.size() < 0x1000) return -1;
  uint32_t m = (uint32_t)d[0] << 24 | d[1] << 16 | d[2] << 8 | d[3];
  if (m == 0x80371240) return 0;
  if (m == 0x37804012) return 1;
  if (m == 0x40123780) return 2;
  return -1;
}

// Extensión en minúsculas sin el punto ("sfc").
std::string extensionDe(const std::string& nombre) {
  size_t p = nombre.find_last_of('.');
  return p == std::string::npos ? "" : minusculas(nombre.substr(p + 1));
}

// Suma de verificación de la cabecera interna de SNES en "base" (0x7FC0 LoROM, 0xFFC0 HiROM).
bool cabeceraSnesValida(const std::vector<uint8_t>& d, size_t inicio, size_t base) {
  if (d.size() < inicio + base + 0x20) return false;
  const uint8_t* c = &d[inicio + base];
  uint16_t complemento = c[0x1C] | (c[0x1D] << 8), suma = c[0x1E] | (c[0x1F] << 8);
  return (uint16_t)(complemento ^ suma) == 0xFFFF;
}

bool leerArchivo(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), {});
  return true;
}

// Lee la primera entrada de juego dentro de un .zip. Devuelve false si no hay.
bool leerDeZip(const std::vector<uint8_t>& zipDatos, std::vector<uint8_t>& out, std::string& nombre) {
  mz_zip_archive zip{};
  if (!mz_zip_reader_init_mem(&zip, zipDatos.data(), zipDatos.size(), 0)) return false;
  bool ok = false;
  mz_uint n = mz_zip_reader_get_num_files(&zip);
  for (mz_uint i = 0; i < n && !ok; ++i) {
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(&zip, i, &st) || st.m_is_directory) continue;
    if (!esExtensionDeJuego(st.m_filename) || st.m_uncomp_size > kMaxRom) continue;
    size_t tam = 0;
    void* p = mz_zip_reader_extract_to_heap(&zip, i, &tam, 0);
    if (p) {
      auto* b = static_cast<uint8_t*>(p);
      out.assign(b, b + tam);
      nombre = st.m_filename;
      mz_free(p);
      ok = true;
    }
  }
  mz_zip_reader_end(&zip);
  return ok;
}

std::string tituloDe(const std::vector<uint8_t>& d, size_t inicio, size_t largo) {
  std::string t;
  for (size_t i = inicio; i < inicio + largo; ++i) {
    uint8_t c = d[i];
    if (c == 0) break;
    t.push_back((c >= 0x20 && c < 0x7F) ? (char)c : ' ');
  }
  while (!t.empty() && t.back() == ' ') t.pop_back();
  while (!t.empty() && t.front() == ' ') t.erase(t.begin());
  return t;
}

}  // namespace

std::optional<RomCargada> cargarRom(const fs::path& archivo, std::string& error) {
  std::vector<uint8_t> datos;
  std::error_code ec;
  uintmax_t tam = fs::file_size(archivo, ec);
  if (!ec && tam > kMaxArchivo) {
    error = kErrGrande;
    return std::nullopt;
  }
  if (!leerArchivo(archivo, datos)) {
    error = kErrAbrir;
    return std::nullopt;
  }
  std::string ext = extensionDe(archivo.filename().u8string());
  if (ext == "zip") {
    std::vector<uint8_t> dentro;
    std::string nombre;
    if (!leerDeZip(datos, dentro, nombre)) {
      error = kErrZip;
      return std::nullopt;
    }
    datos = std::move(dentro);
    ext = extensionDe(nombre);
  }

  RomCargada r;
  static const uint8_t kLogoGb[4] = {0xCE, 0xED, 0x66, 0x66};
  // Igual que mGBA: byte fijo 0x96 en la cabecera e instrucción de salto ARM (0xEA) al inicio.
  if (datos.size() >= 0xC0 && datos[0xB2] == 0x96 && datos[3] == 0xEA) {
    r.consola = Consola::GBA;
    r.extension = "gba";
    r.titulo = tituloDe(datos, 0xA0, 12);
  } else if (datos.size() >= 0x150 && std::memcmp(&datos[0x104], kLogoGb, 4) == 0) {
    bool cgb = datos[0x143] == 0x80 || datos[0x143] == 0xC0;
    r.consola = cgb ? Consola::GBC : Consola::GB;
    r.extension = cgb ? "gbc" : "gb";
    r.titulo = tituloDe(datos, 0x134, cgb ? 11 : 16);
  } else if (int orden = ordenN64(datos); orden >= 0) {
    // N64: los primeros bytes dicen el orden (z64, v64 o n64); el título se lee en orden z64
    r.consola = Consola::N64;
    r.extension = orden == 0 ? "z64" : orden == 1 ? "v64" : "n64";
    std::vector<uint8_t> cabecera(datos.begin(), datos.begin() + 0x40);
    for (size_t i = 0; i < cabecera.size(); i += 4) {
      uint8_t a = cabecera[i], b = cabecera[i + 1], c = cabecera[i + 2], d = cabecera[i + 3];
      if (orden == 1) { cabecera[i] = b; cabecera[i + 1] = a; cabecera[i + 2] = d; cabecera[i + 3] = c; }
      if (orden == 2) { cabecera[i] = d; cabecera[i + 1] = c; cabecera[i + 2] = b; cabecera[i + 3] = a; }
    }
    r.titulo = tituloDe(cabecera, 0x20, 20);
  } else if (datos.size() >= 16 && std::memcmp(datos.data(), "NES\x1A", 4) == 0) {
    r.consola = Consola::NES;
    r.extension = "nes";
  } else if (ext == "sfc" || ext == "smc") {
    // Algunos .smc traen 512 bytes de copiadora delante; solo se saltan para leer el título.
    size_t inicio = datos.size() % 1024 == 512 ? 512 : 0;
    r.consola = Consola::SNES;
    r.extension = ext;
    for (size_t base : {(size_t)0x7FC0, (size_t)0xFFC0}) {
      if (cabeceraSnesValida(datos, inicio, base)) {
        r.titulo = tituloDe(datos, inicio + base, 21);
        break;
      }
    }
  } else {
    error = kErrNoJuego;
    return std::nullopt;
  }
  if (r.titulo.empty()) r.titulo = archivo.stem().u8string();
  r.crc32 = (uint32_t)mz_crc32(MZ_CRC32_INIT, datos.data(), datos.size());
  r.datos = std::move(datos);
  return r;
}
