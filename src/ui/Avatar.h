#pragma once
#include "imgui.h"
#include "core/Perfil.h"

// Dibuja el avatar del perfil: un círculo de su color con la inicial o un dibujo blanco.
// avatar < 0 = sin perfil (silueta de persona en gris).
void dibujarAvatar(ImDrawList* dl, ImVec2 centro, float radio, int avatar, uint32_t color, const std::string& nombre);
