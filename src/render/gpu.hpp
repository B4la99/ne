#pragma once                    // Header wird nur einmal eingebunden
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/object.hpp"

// Laedt eine kompilierte Shader-Datei (.spv, Pfad ab dem Ordner der .exe).
// uniforms/samplers = wie viele Uniform Buffer / Texturen der Shader benutzt.
// Gibt nullptr zurueck, wenn die Datei fehlt oder der Shader nicht passt.
SDL_GPUShader* loadShader(SDL_GPUDevice* device, const char* file,
                          SDL_GPUShaderStage stage, Uint32 uniforms, Uint32 samplers);

// Header = was die Klasse kann. Der Code dazu steht in gpu.cpp.
class Gpu {
public:
    Gpu() = default;
    ~Gpu();                               // räumt automatisch auf

    Gpu(const Gpu&) = delete;             // Kopien würden alles doppelt freigeben
    Gpu& operator=(const Gpu&) = delete;

    bool start(SDL_Window* win);          // einmal am Anfang

    // Pro Frame, in dieser Reihenfolge:
    bool colcoms();                       // 1. Command Buffer holen
    bool getPic();                        // 2. Bild holen (passt den Depth Buffer an die Fenstergroesse an)
    void beginPass(SDL_FColor color);     // 3. Render Pass starten, Bild und Tiefe leeren
    void draw(const Mesh& mesh, const glm::mat4& mvp);                          // 4. ein Objekt ohne Textur (weiss)
    void draw(const Mesh& mesh, const Texture& tex, const glm::mat4& mvp);      // 4. ein Objekt mit Textur, beliebig oft
    void draw(const Object& obj, const glm::mat4& viewProj);                    // 4. ein Object: Matrix baut Gpu selbst
    void draw(const SkinnedObject& obj, const glm::mat4& viewProj);             // 4. ein Object mit Skelett (Bone-Matrizen aus obj.bones)
    // Pipeline im laufenden Render Pass binden (nur wenn sie nicht schon aktiv ist). Wer eine eigene Pipeline
    // benutzt (Draw2D), muss sie hierueber binden, damit Gpu weiss, was gerade aktiv ist.
    void usePipeline(SDL_GPUGraphicsPipeline* p);
    void endPass();                       // 5. Render Pass beenden
    bool subGpu();                        // 6. abschicken

    SDL_GPUDevice* getDevice() const { return device; }  // braucht Mesh::create

    // Fuer Klassen, die selbst in den Frame zeichnen (Draw2D)
    SDL_GPUCommandBuffer* getCmd() const { return cmd; }     // gilt ab colcoms()
    SDL_GPURenderPass* getPass() const { return pass; }      // gilt zwischen beginPass und endPass
    SDL_GPUTextureFormat getDepthFormat() const { return depthFormat; }
    SDL_GPUTextureFormat getColorFormat() const { return SDL_GetGPUSwapchainTextureFormat(device, window); }

private:
    bool createPipeline();                // braucht nur start()
    bool createSkinPipeline();            // zweite Pipeline fuer Meshes mit Skelett
    // Baut eine Pipeline mit dem Fragment Shader basic.frag. vertFile/uniforms = Vertex Shader,
    // pitch/attrs = wie ein Vertex im Buffer aussieht. Fuer beide Pipelines gleich: Depth Test, Culling.
    SDL_GPUGraphicsPipeline* buildPipeline(const char* vertFile, Uint32 vertUniforms, Uint32 pitch,
                                           const SDL_GPUVertexAttribute* attrs, Uint32 numAttrs);
    bool createDepth(Uint32 w, Uint32 h); // neuer Depth Buffer (Start und Fenster-Resize)

    SDL_Window* window = nullptr;                 // gehört main, nicht uns
    SDL_GPUDevice* device = nullptr;              // die Grafikkarte
    SDL_GPUGraphicsPipeline* pipeline = nullptr;  // Shader + Einstellungen
    SDL_GPUGraphicsPipeline* skinPipeline = nullptr;  // dasselbe mit Skinning-Vertex-Shader (skin.vert)
    SDL_GPUGraphicsPipeline* activePipeline = nullptr;  // welche gerade im Render Pass gebunden ist
    SDL_GPUCommandBuffer* cmd = nullptr;          // Befehlsliste eines Frames
    SDL_GPUTexture* screen = nullptr;             // Bild eines Frames
    SDL_GPURenderPass* pass = nullptr;            // laeuft nur zwischen beginPass und endPass

    Texture white;                                // 1x1 weisse Textur, wenn ein Objekt keine hat

    SDL_GPUTexture* depth = nullptr;              // Tiefenwerte, ein Wert pro Pixel
    SDL_GPUTextureFormat depthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    Uint32 depthW = 0;                            // Groesse des Depth Buffers
    Uint32 depthH = 0;
};
