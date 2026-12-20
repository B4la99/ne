#pragma once
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/transform.hpp"


// Ein Ding in der Welt: Form + Bild + Position
// Der Object gehoeren Mesh und Textur NICHT, er zeigt nur auf sie.
// So benutzen 100 Wuerfel dasselbe Mesh und dieselbe Textur.
// Mesh und Textur muessen laenger leben als alle Objects, die auf sie zeigen.
struct Object{

    const Mesh* mesh = nullptr;
    const Texture* texture = nullptr;       // nullptr = keine Textur (nur Vertex-Farbe)
    Transform transform;

};
