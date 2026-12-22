#pragma once
#include <SDL3/SDL.h>
#include "render/texture.hpp"

struct cgltf_data;      // cgltf-Typ nur ankuendigen: so braucht niemand ausser den Loadern die cgltf-Header

// Laedt die Basisfarben-Textur des ersten Materials, das eine hat (eingebettet oder als Datei neben dem Modell).
// file = Pfad des Modells wie bei Model::load (fuer relative Bilder). Gibt false zurueck, wenn es keine Textur
// gibt oder sie nicht geladen werden konnte (das Modell wird dann ohne Textur gezeigt).
// Gemeinsam benutzt von Model und SkinnedModel.
bool gltfLoadTexture(SDL_GPUDevice* dev, const cgltf_data* data, const char* file, bool smooth, Texture& out);
