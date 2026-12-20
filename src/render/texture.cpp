#include "render/texture.hpp"
#include <string>

#define STB_IMAGE_IMPLEMENTATION    // stb ist eine Header-Library: genau EINE .cpp bekommt den Code
#include <stb_image.h>


bool Texture::load(SDL_GPUDevice* dev, const char* file, bool smooth){

    // Datei lesen (wie bei den Shadern ab dem Ordner der .exe)
    std::string path = std::string(SDL_GetBasePath()) + file;
    size_t size = 0;
    void* fileData = SDL_LoadFile(path.c_str(), &size);
    if(!fileData){
        SDL_Log("Textur '%s': %s", path.c_str(), SDL_GetError());
        return false;
    }
    bool ok = loadFromMemory(dev, (const Uint8*)fileData, size, smooth);
    SDL_free(fileData);
    if(!ok) SDL_Log("Textur '%s' konnte nicht geladen werden", path.c_str());
    return ok;
}


bool Texture::loadFromMemory(SDL_GPUDevice* dev, const Uint8* data, size_t size, bool smooth){

    // Bild entpacken: w, h = Groesse, n = Kanaele im Original, 4 = wir wollen immer RGBA
    int w = 0, h = 0, n = 0;
    Uint8* pixels = stbi_load_from_memory((const stbi_uc*)data, (int)size, &w, &h, &n, 4);
    if(!pixels){
        SDL_Log("Bild entpacken: %s", stbi_failure_reason());
        return false;
    }

    bool ok = create(dev, w, h, pixels, smooth);
    stbi_image_free(pixels);
    return ok;
}


bool Texture::create(SDL_GPUDevice* dev, int w, int h, const Uint8* rgba, bool smooth){

    // create() nur einmal, und nicht mit leeren Daten
    if(device || !dev || w <= 0 || h <= 0 || !rgba) return false;

    device = dev;
    Uint32 bytes = (Uint32)w * (Uint32)h * 4;

    // 1. Die Textur auf der GPU anlegen
    SDL_GPUTextureCreateInfo tInfo = {};
    tInfo.type = SDL_GPU_TEXTURETYPE_2D;
    tInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;   // 4 Bytes pro Pixel
    tInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;            // wird im Shader gelesen
    tInfo.width = (Uint32)w;
    tInfo.height = (Uint32)h;
    tInfo.layer_count_or_depth = 1;
    tInfo.num_levels = 1;                                  // keine Mipmaps (kommt vielleicht spaeter)
    texture = SDL_CreateGPUTexture(device, &tInfo);

    // 2. Der Sampler: wie wird gelesen?
    SDL_GPUFilter filter = smooth ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
    SDL_GPUSamplerCreateInfo sInfo = {};
    sInfo.min_filter = filter;                             // Bild wird kleiner dargestellt
    sInfo.mag_filter = filter;                             // Bild wird groesser dargestellt
    sInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;   // ausserhalb 0..1: wiederholen
    sInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler = SDL_CreateGPUSampler(device, &sInfo);

    // 3. Transfer Buffer: hier darf die CPU schreiben
    SDL_GPUTransferBufferCreateInfo tbInfo = {};
    tbInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbInfo.size = bytes;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &tbInfo);

    bool ok = false;
    if(texture && sampler && transfer){
        void* data = SDL_MapGPUTransferBuffer(device, transfer, false);
        if(data){
            SDL_memcpy(data, rgba, bytes);
            SDL_UnmapGPUTransferBuffer(device, transfer);

            // 4. Der GPU sagen: kopier die Pixel in die Textur
            SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
            if(cmd){
                SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);

                SDL_GPUTextureTransferInfo src = {};
                src.transfer_buffer = transfer;
                src.offset = 0;
                src.pixels_per_row = (Uint32)w;      // Pixel von einer Zeile zur naechsten
                src.rows_per_layer = (Uint32)h;

                SDL_GPUTextureRegion dst = {};
                dst.texture = texture;
                dst.w = (Uint32)w;                   // ganzes Bild
                dst.h = (Uint32)h;
                dst.d = 1;

                SDL_UploadToGPUTexture(copy, &src, &dst, false);
                SDL_EndGPUCopyPass(copy);
                ok = SDL_SubmitGPUCommandBuffer(cmd);
            }
        }
    }

    if(!ok) SDL_Log("Textur: %s", SDL_GetError());
    if(transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if(!ok) destroy();      // nichts Halbfertiges behalten
    return ok;
}


void Texture::destroy(){
    if(!device) return;     // nichts erzeugt, oder schon freigegeben
    if(sampler) SDL_ReleaseGPUSampler(device, sampler);
    if(texture) SDL_ReleaseGPUTexture(device, texture);
    sampler = nullptr;
    texture = nullptr;
    device = nullptr;
}


void Texture::bind(SDL_GPURenderPass* pass, Uint32 slot) const{
    SDL_GPUTextureSamplerBinding binding = {texture, sampler};
    SDL_BindGPUFragmentSamplers(pass, slot, &binding, 1);
}
