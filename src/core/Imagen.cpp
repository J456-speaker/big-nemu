#include "core/Imagen.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_GIF
#define STBI_NO_STDIO
#include "stb_image.h"

bool esImagenValida(const uint8_t* datos, size_t tam) {
  int w = 0, h = 0, n = 0;
  if (!datos || tam == 0 || tam > 0x7fffffff) return false;
  return stbi_info_from_memory(datos, (int)tam, &w, &h, &n) && w > 0 && h > 0 && w <= 8192 && h <= 8192;
}
