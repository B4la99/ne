#pragma once
#include <SDL3/SDL.h>


// Ein Bild auf der GPU, dazu ein Sampler (= wie das Bild gelesen wird)
class Texture{

    public:

        Texture() = default;
        ~Texture() { destroy(); }

        // Kopieren verboten, sonst wird die Textur doppelt freigegeben
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        // Aus einer Bilddatei (PNG, JPG ...). file = Pfad ab dem Ordner der .exe
        // smooth: false = harte Pixel (Pixel-Look), true = weich gemischt
        bool load(SDL_GPUDevice* dev, const char* file, bool smooth = false);

        // Aus einer Bilddatei, die schon im Speicher liegt (z.B. in einer .glb eingebettet)
        // data/size = die komprimierten Bytes der PNG/JPG-Datei, NICHT die Pixel
        bool loadFromMemory(SDL_GPUDevice* dev, const Uint8* data, size_t size, bool smooth = false);

        // Aus Rohdaten: rgba = w * h * 4 Bytes (je Pixel: r, g, b, a)
        bool create(SDL_GPUDevice* dev, int w, int h, const Uint8* rgba, bool smooth = false);

        // Freigeben. Muss VOR SDL_DestroyGPUDevice passieren.
        void destroy();

        // Pro Frame: im Render Pass an den Fragment Shader haengen
        void bind(SDL_GPURenderPass* pass, Uint32 slot = 0) const;

    private:

        //Private Variable
        SDL_GPUDevice* device = nullptr;        // gehoert Gpu, wird nur gemerkt
        SDL_GPUTexture* texture = nullptr;      // die Pixel
        SDL_GPUSampler* sampler = nullptr;      // Filter und Wiederholung

};
