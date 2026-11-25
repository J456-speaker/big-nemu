#include "core/Fondos.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>

#include "core/Imagen.h"
#include "core/Texto.h"
#include "stb_image.h"

namespace fs = std::filesystem;

namespace {
std::string extension(const fs::path& p) {
  std::string e = p.extension().u8string();
  std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  return e;
}
bool esExtensionFondo(const fs::path& p) {
  std::string e = extension(p);
  return e == ".png" || e == ".jpg" || e == ".jpeg" || e == ".gif";
}
void agregarDe(const fs::path& carpeta, bool propio, std::vector<FondoInfo>& out) {
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(carpeta, ec))
    if (e.is_regular_file(ec) && esExtensionFondo(e.path())) out.push_back({e.path(), propio});
}
}  // namespace

std::vector<FondoInfo> listarTodosLosFondos(const fs::path& carpetaTema, const fs::path& carpetaPropios) {
  std::vector<FondoInfo> out;
  agregarDe(carpetaTema / "Fondos", false, out);
  std::error_code ec;
  if (out.empty() && fs::exists(carpetaTema / "fondo.png", ec)) out.push_back({carpetaTema / "fondo.png", false});
  agregarDe(carpetaPropios, true, out);
  std::stable_sort(out.begin(), out.end(), [](const FondoInfo& a, const FondoInfo& b) {
    return normalizarTexto(a.ruta.stem().u8string()) < normalizarTexto(b.ruta.stem().u8string());
  });
  return out;
}

ResultadoFondo agregarFondoPropio(const fs::path& carpetaPropios, const fs::path& imagen) {
  const char* kMala = "Esa imagen no se puede usar. Elige un archivo PNG, JPG o GIF.";
  std::error_code ec;
  uintmax_t tam = fs::file_size(imagen, ec);
  if (ec || tam == 0 || tam > 60ull * 1024 * 1024 || !esExtensionFondo(imagen)) return {false, kMala, ""};
  std::vector<uint8_t> bytes((size_t)tam);
  {
    std::ifstream f(imagen, std::ios::binary);
    f.read(reinterpret_cast<char*>(bytes.data()), (std::streamsize)tam);
    if (!f) return {false, kMala, ""};
  }
  if (!esImagenValida(bytes.data(), bytes.size())) return {false, kMala, ""};
  fs::create_directories(carpetaPropios, ec);
  std::string nombre = imagen.stem().u8string();
  quitarFondoPropio(carpetaPropios, nombre);  // reemplaza uno con el mismo nombre
  std::string ext = extension(imagen) == ".jpeg" ? ".jpg" : extension(imagen);
  fs::copy_file(imagen, carpetaPropios / fs::u8path(nombre + ext), fs::copy_options::overwrite_existing, ec);
  if (ec) return {false, "No se pudo copiar el fondo a la carpeta Datos.", ""};
  return {true, "Fondo agregado.", nombre};
}

void quitarFondoPropio(const fs::path& carpetaPropios, const std::string& nombre) {
  std::error_code ec;
  for (const char* e : {".png", ".jpg", ".jpeg", ".gif"}) fs::remove(carpetaPropios / fs::u8path(nombre + e), ec);
}

bool decodificarGif(const std::vector<uint8_t>& bytes, int& ancho, int& alto, std::vector<CuadroGif>& cuadros) {
  cuadros.clear();
  if (bytes.size() < 6 || bytes[0] != 'G' || bytes[1] != 'I' || bytes[2] != 'F') return false;
  int* retrasos = nullptr;
  int n = 0, comp = 0;
  unsigned char* px =
      stbi_load_gif_from_memory(bytes.data(), (int)bytes.size(), &retrasos, &ancho, &alto, &n, &comp, 4);
  if (!px) return false;
  size_t porCuadro = (size_t)ancho * (size_t)alto * 4;
  for (int i = 0; i < n; ++i) {
    CuadroGif c;
    c.rgba.assign(px + i * porCuadro, px + (i + 1) * porCuadro);
    c.ms = (retrasos && retrasos[i] > 0) ? retrasos[i] : 100;
    if (c.ms < 20) c.ms = 100;  // como los navegadores: retrasos muy cortos se tratan como 100 ms
    cuadros.push_back(std::move(c));
  }
  stbi_image_free(px);
  free(retrasos);  // stb_image reserva los retrasos con malloc
  return !cuadros.empty();
}

double progresoTransicion(double s, double dur) {
  if (dur <= 0) return 1;
  double x = std::clamp(s / dur, 0.0, 1.0);
  return 1 - std::pow(1 - x, 3);  // ease-out cúbico
}

bool migrarCarpetaDatos(const fs::path& vieja, const fs::path& nueva) {
  std::error_code ec;
  if (!fs::is_directory(vieja, ec) || fs::exists(nueva, ec)) return false;
  fs::create_directories(nueva.parent_path(), ec);
  fs::rename(vieja, nueva, ec);
  return !ec;
}
