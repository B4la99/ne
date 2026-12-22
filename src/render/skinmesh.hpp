#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "render/mesh.hpp"


// Maximale Anzahl Joints (= Bone-Matrizen im Shader). Steht auch in shaders/skin.vert (bones[64]).
constexpr int MAX_BONES = 64;


// Eine Ecke eines Meshes mit Skelett: wie Vertex, plus Joints und Gewichte.
// joints[k]  = Index des k-ten Joints, der diese Ecke bewegt
// weights[k] = wie stark (Summe aller vier = 1). Ungenutzte Plaetze: Joint 0 mit Gewicht 0.
struct SkinVertex{
    float x, y, z;
    float r, g, b;
    float u, v;
    Uint8 joints[4];
    float weights[4];
};

// Rohdaten, noch nicht auf der GPU (kommen vom Loader oder von dir)
struct SkinMeshData{
    std::vector<SkinVertex> vertices;
    std::vector<Uint16> indices;
};


// Wie Mesh, aber mit SkinVertex. Wird mit Gpu::draw(const SkinnedObject&, ...) gezeichnet.
class SkinnedMesh{

    public:

        SkinnedMesh() = default;

        // Kopieren verboten (Mesh besitzt GPU-Buffer)
        SkinnedMesh(const SkinnedMesh&) = delete;
        SkinnedMesh& operator=(const SkinnedMesh&) = delete;

        // Einmal aufrufen. false bei leeren Daten, zweitem Aufruf oder Joint-Index >= MAX_BONES.
        bool create(SDL_GPUDevice* dev, const SkinMeshData& data);

        // Macht Gpu::draw fuer dich
        void draw(SDL_GPURenderPass* pass) const { mesh.draw(pass); }

    private:

        //Private Variable
        Mesh mesh;      // Buffer + Zeichnen uebernimmt Mesh, hier nur mit anderem Vertex-Format

};
