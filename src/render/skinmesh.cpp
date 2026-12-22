#include "render/skinmesh.hpp"


bool SkinnedMesh::create(SDL_GPUDevice* dev, const SkinMeshData& data){

    // Jeder Joint-Index muss in die Bone-Liste des Shaders passen, sonst liest er ins Leere
    for(const SkinVertex& v : data.vertices){
        for(int k = 0; k < 4; k++){
            if(v.joints[k] >= MAX_BONES){
                SDL_Log("SkinnedMesh: Joint-Index %d >= MAX_BONES (%d)", (int)v.joints[k], MAX_BONES);
                return false;
            }
        }
    }
    return mesh.createRaw(dev, data.vertices.data(), (Uint32)(data.vertices.size() * sizeof(SkinVertex)), data.indices);
}
