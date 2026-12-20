#pragma once
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "render/texture.hpp"

class Gpu;


// Eine Ecke fuer 2D: Position in PIXELN, Textur-Koordinate, Farbe mit Alpha
struct Vertex2D {
    float x, y;
    float u, v;
    float r, g, b, a;
};


// Zeichnet 2D: Rechtecke, Bilder (Sprites) und Text, in Pixel-Koordinaten.
// (0,0) = oben links, x nach rechts, y nach UNTEN. Alles wird ueber das 3D-Bild gelegt.
//
// Ablauf pro Frame (die Reihenfolge ist wichtig!):
//   ui.begin(w, h);                      // Fenstergroesse in Pixeln, startet eine neue Liste
//   ui.rect(...); ui.text(...);          // beliebig viele, werden nur GESAMMELT
//   gpu.colcoms(); gpu.getPic();
//   ui.upload(gpu);                      // Daten zur GPU. VOR beginPass (Copy Pass geht nicht im Render Pass)
//   gpu.beginPass(...); 3D zeichnen;
//   ui.draw(gpu);                        // ZULETZT im Pass, damit 2D oben liegt
//   gpu.endPass(); gpu.subGpu();
//
// Gezeichnet wird in der Reihenfolge der Aufrufe: was zuerst kommt, liegt unten.
// Farben sind vec4(r, g, b, a) mit 0..1. a = 1 deckend, a = 0 unsichtbar.
// WICHTIG: Draw2D muss vor SDL_DestroyGPUDevice sterben -> in main NACH Gpu anlegen.
class Draw2D{

    public:

        Draw2D() = default;
        ~Draw2D() { destroy(); }

        // Kopieren verboten (GPU-Ressourcen)
        Draw2D(const Draw2D&) = delete;
        Draw2D& operator=(const Draw2D&) = delete;

        // Einmal am Anfang: Pipeline, Buffer, weisse Textur
        bool create(Gpu& gpu);
        void destroy();

        // Pro Frame: neue Liste. w, h = Fenstergroesse in Pixeln (SDL_GetWindowSizeInPixels)
        void begin(float w, float h);

        // Gefuelltes Rechteck. x,y = linke obere Ecke, w,h = Groesse
        void rect(float x, float y, float w, float h, const glm::vec4& color);

        // Nur der Rand, thick = Dicke in Pixeln (nach innen)
        void rectOutline(float x, float y, float w, float h, float thick, const glm::vec4& color);

        // Ganzes Bild. tint = Farbe, mit der das Bild multipliziert wird (weiss = unveraendert)
        void image(const Texture& tex, float x, float y, float w, float h,
                   const glm::vec4& tint = glm::vec4(1.0f));

        // Ausschnitt eines Bildes (Sprite Sheet). u0,v0 = obere linke Ecke, u1,v1 = untere rechte,
        // jeweils 0..1 im Bild (0,0 = oben links)
        void imageRegion(const Texture& tex, float x, float y, float w, float h,
                         float u0, float v0, float u1, float v1,
                         const glm::vec4& tint = glm::vec4(1.0f));

        // Text. x,y = linke obere Ecke. scale = Vergroesserung (1 = winzig, 2 = gut lesbar)
        // Nur ASCII (Zeichen 32..126) und '\n'. Alles andere (ae, oe, ue, ss ...) wird zu '?'.
        void text(float x, float y, const std::string& str, const glm::vec4& color, float scale = 2.0f);

        // Groesse eines Textes in Pixeln (z.B. zum Zentrieren)
        float textWidth(const std::string& str, float scale = 2.0f) const;
        float textHeight(const std::string& str, float scale = 2.0f) const;

        // Siehe Ablauf oben
        void upload(Gpu& gpu);
        void draw(Gpu& gpu);

    private:

        // Ein Rechteck aus 4 Ecken und 6 Indices in die Liste (tex = welches Bild)
        void quad(const Texture* tex, float x, float y, float w, float h,
                  float u0, float v0, float u1, float v1, const glm::vec4& c);

        // Gleiche Textur hintereinander = ein Draw Call
        struct Batch {
            const Texture* tex;
            Uint32 firstIndex;
            Uint32 indexCount;
        };

        static constexpr Uint32 MAX_QUADS = 8192;               // pro Frame (8192 * 4 = 32768 Ecken, passt in Uint16)

        //Private Variable
        SDL_GPUDevice* device = nullptr;                        // gehoert Gpu, wird nur gemerkt
        SDL_GPUGraphicsPipeline* pipeline = nullptr;            // Shader + Blending, ohne Depth Test
        SDL_GPUBuffer* vertexBuffer = nullptr;                  // wird jeden Frame neu gefuellt
        SDL_GPUBuffer* indexBuffer = nullptr;                   // fest: 0,1,2, 2,3,0, 4,5,6 ...
        SDL_GPUTransferBuffer* transfer = nullptr;              // Weg CPU -> GPU, jeden Frame benutzt
        Texture white;                                          // 1x1 weiss fuer Rechtecke und Text

        std::vector<Vertex2D> verts;                            // gesammelte Ecken dieses Frames
        std::vector<Batch> batches;                             // gesammelte Draw Calls dieses Frames
        glm::mat4 proj = glm::mat4(1.0f);                       // Pixel -> Bildschirm
        bool warned = false;                                    // "zu viele" nur einmal melden

};
