#pragma once
#include <cstddef>
#include <cstdint>

// true si los bytes son una imagen PNG o JPG que se puede mostrar.
bool esImagenValida(const uint8_t* datos, size_t tam);
