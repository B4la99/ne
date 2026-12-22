#include "render/mesh.hpp"



Mesh::~Mesh(){
    if(!device) return;     // create() lief nie
    if(vertexBuffer) SDL_ReleaseGPUBuffer(device, vertexBuffer);
    if(indexBuffer) SDL_ReleaseGPUBuffer(device, indexBuffer);
}


bool Mesh::create(SDL_GPUDevice* dev, const std::vector<Vertex>& vertices, const std::vector<Uint16>& indices){
    return createRaw(dev, vertices.data(), (Uint32)(vertices.size() * sizeof(Vertex)), indices);
}


bool Mesh::createRaw(SDL_GPUDevice* dev, const void* vertexData, Uint32 vertexBytes, const std::vector<Uint16>& indices){

    // create() nur einmal, und nicht mit leeren Daten
    if(device || !dev || !vertexData || vertexBytes == 0 || indices.empty()) return false;

    device = dev;
    indexCount = (Uint32)indices.size();

    // Groesse in Bytes
    Uint32 vSize = vertexBytes;
    Uint32 iSize = (Uint32)(indices.size() * sizeof(Uint16));

    // 1. Die zwei Buffer auf der GPU anlegen
    SDL_GPUBufferCreateInfo vInfo = {};
    vInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vInfo.size = vSize;
    vertexBuffer = SDL_CreateGPUBuffer(device, &vInfo);

    SDL_GPUBufferCreateInfo iInfo = {};
    iInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    iInfo.size = iSize;
    indexBuffer = SDL_CreateGPUBuffer(device, &iInfo);

    // 2. Ein Transfer Buffer fuer beides (hier darf die CPU schreiben)
    SDL_GPUTransferBufferCreateInfo tInfo = {};
    tInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tInfo.size = vSize + iSize;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &tInfo);

    if(!vertexBuffer || !indexBuffer || !transfer){
        SDL_Log("Mesh Buffer: %s", SDL_GetError());
        if(transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    // 3. Reinkopieren: erst Vertices, direkt dahinter Indices
    Uint8* data = (Uint8*)SDL_MapGPUTransferBuffer(device, transfer, false);
    if(!data){
        SDL_Log("Mesh Map: %s", SDL_GetError());
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }
    SDL_memcpy(data, vertexData, vSize);
    SDL_memcpy(data + vSize, indices.data(), iSize);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    // 4. Der GPU sagen: kopier vom Transfer Buffer in die echten Buffer
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if(!cmd){
        SDL_Log("Mesh Upload: %s", SDL_GetError());
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);

    SDL_GPUTransferBufferLocation vSrc = {transfer, 0};      // ab Byte 0
    SDL_GPUBufferRegion vDst = {vertexBuffer, 0, vSize};
    SDL_UploadToGPUBuffer(copy, &vSrc, &vDst, false);

    SDL_GPUTransferBufferLocation iSrc = {transfer, vSize};  // ab hinter den Vertices
    SDL_GPUBufferRegion iDst = {indexBuffer, 0, iSize};
    SDL_UploadToGPUBuffer(copy, &iSrc, &iDst, false);

    SDL_EndGPUCopyPass(copy);
    bool ok = SDL_SubmitGPUCommandBuffer(cmd);

    SDL_ReleaseGPUTransferBuffer(device, transfer);         // wird nicht mehr gebraucht
    return ok;
}


bool Mesh::create(SDL_GPUDevice* dev, const MeshData& data){
    return create(dev, data.vertices, data.indices);
}


void Mesh::draw(SDL_GPURenderPass* pass) const{
    SDL_GPUBufferBinding vBind = {vertexBuffer, 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vBind, 1);

    SDL_GPUBufferBinding iBind = {indexBuffer, 0};
    SDL_BindGPUIndexBuffer(pass, &iBind, SDL_GPU_INDEXELEMENTSIZE_16BIT);  // 16BIT = Uint16

    // Indexed: die GPU liest die Ecken in der Reihenfolge der Indices
    SDL_DrawGPUIndexedPrimitives(pass, indexCount, 1, 0, 0, 0);
}
