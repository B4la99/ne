#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "render/mesh.hpp"
#include "render/skinmesh.hpp"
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


// Wie Object, aber mit Skelett: die Form wird von den Bone-Matrizen verformt.
// bones zeigt auf Animator::bones() (oder eine eigene Liste). Ohne bones (nullptr) steht das Mesh in Bind-Pose.
// Gezeichnet wird mit Gpu::draw(const SkinnedObject&, viewProj).
struct SkinnedObject{

    const SkinnedMesh* mesh = nullptr;
    const Texture* texture = nullptr;                   // nullptr = keine Textur (nur Vertex-Farbe)
    const std::vector<glm::mat4>* bones = nullptr;      // gehoert dem Animator, Eintraege = Joints
    Transform transform;

};
