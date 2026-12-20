#include "render/gpu.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <cstddef>      // offsetof
#include <string>

// Lädt eine kompilierte Shader-Datei (.spv).
// (Deklaration in gpu.hpp, damit auch Draw2D Shader laden kann)
SDL_GPUShader* loadShader(SDL_GPUDevice* device, const char* file,
                                 SDL_GPUShaderStage stage, Uint32 uniforms, Uint32 samplers) {
    // Pfad ab dem Ordner der .exe, damit es egal ist, von wo du startest
    std::string path = std::string(SDL_GetBasePath()) + file;

    size_t size = 0;
    void* code = SDL_LoadFile(path.c_str(), &size);
    if (!code) return nullptr;

    SDL_GPUShaderCreateInfo info = {};              // {} setzt alles auf 0
    info.code = static_cast<const Uint8*>(code);
    info.code_size = size;
    info.entrypoint = "main";                       // Startfunktion im Shader
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;                             // Vertex oder Fragment
    info.num_uniform_buffers = uniforms;            // Anzahl Uniforms im Shader
    info.num_samplers = samplers;                   // Anzahl Texturen im Shader

    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
    SDL_free(code);                                 // Datei wird nicht mehr gebraucht
    return shader;
}

Gpu::~Gpu() {
    if (!device) return;                            // start() lief nie
    white.destroy();                                // Texturen vor dem Device freigeben
    // Reihenfolge: erst alles, was zum Device gehört, dann das Device
    if (depth) SDL_ReleaseGPUTexture(device, depth);
    if (pipeline) SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
    if (window) SDL_ReleaseWindowFromGPUDevice(device, window);
    SDL_DestroyGPUDevice(device);
}

bool Gpu::start(SDL_Window* win) {
    window = win;
    // SPIRV = unser Shader-Format, true = Debug-Meldungen an
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);

    // Claim = das Device darf in dieses Fenster zeichnen
    if (!window || !device || !SDL_ClaimWindowForGPUDevice(device, window)) {
        SDL_Log("Fehler: %s", SDL_GetError());
        return false;
    }

    // Depth Buffer: D32_FLOAT ist fast ueberall da, sonst D24 nehmen
    if (!SDL_GPUTextureSupportsFormat(device, depthFormat, SDL_GPU_TEXTURETYPE_2D,
                                      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))
        depthFormat = SDL_GPU_TEXTUREFORMAT_D24_UNORM;

    if (!createPipeline()) return false;   // der Depth Buffer selbst entsteht in getPic()

    // 1 weisser Pixel: Objekte ohne Textur zeigen so nur ihre Vertex-Farbe
    const Uint8 whitePixel[4] = {255, 255, 255, 255};
    return white.create(device, 1, 1, whitePixel);
}

bool Gpu::createPipeline() {
    SDL_GPUShader* vert = loadShader(device, "basic.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, 1, 0);
    SDL_GPUShader* frag = loadShader(device, "basic.frag.spv", SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 1);

    if (vert && frag) {
        // Das Format muss zum Fenster passen
        SDL_GPUColorTargetDescription color = {};
        color.format = SDL_GetGPUSwapchainTextureFormat(device, window);

        SDL_GPUGraphicsPipelineCreateInfo info = {};
        info.vertex_shader = vert;
        info.fragment_shader = frag;
        info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;  // je 3 Punkte = 1 Dreieck
        info.target_info.color_target_descriptions = &color;
        info.target_info.num_color_targets = 1;

        // Der GPU erklären, wie ein Vertex im Buffer aussieht
        SDL_GPUVertexBufferDescription bufDesc = {};
        bufDesc.slot = 0;
        bufDesc.pitch = sizeof(Vertex);           // so groß ist eine Ecke
        bufDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute attr[3] = {
            // location, slot, Typ, Position im struct
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, x)},
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, r)},
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, u)},   // Textur-Koordinate
        };

        info.vertex_input_state.vertex_buffer_descriptions = &bufDesc;
        info.vertex_input_state.num_vertex_buffers = 1;
        info.vertex_input_state.vertex_attributes = attr;
        info.vertex_input_state.num_vertex_attributes = 3;

        // Depth Test: ein Pixel wird nur gemalt, wenn er naeher an der Kamera ist
        // als das, was schon an dieser Stelle steht.
        info.depth_stencil_state.enable_depth_test = true;
        info.depth_stencil_state.enable_depth_write = true;                 // Tiefe merken
        info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;       // kleiner = naeher
        info.target_info.has_depth_stencil_target = true;
        info.target_info.depth_stencil_format = depthFormat;                // muss zur Textur passen

        // Rückseiten nicht zeichnen. Vorne = Ecken gegen den Uhrzeigersinn.
        // (Mit Depth Buffer ist das nur noch eine Sparmassnahme, keine Pflicht mehr.)
        info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
        info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;

        pipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    }

    // Die Pipeline hat alles übernommen, die Shader können weg
    if (vert) SDL_ReleaseGPUShader(device, vert);
    if (frag) SDL_ReleaseGPUShader(device, frag);

    if (!pipeline) SDL_Log("Pipeline: %s", SDL_GetError());
    return pipeline != nullptr;
}

bool Gpu::colcoms() {
    // Befehle werden erst gesammelt und später auf einmal abgeschickt
    cmd = SDL_AcquireGPUCommandBuffer(device);
    return cmd != nullptr;
}

bool Gpu::createDepth(Uint32 w, Uint32 h) {
    // Den alten wegwerfen (SDL wartet, bis die GPU damit fertig ist)
    if (depth) SDL_ReleaseGPUTexture(device, depth);

    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = depthFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;   // wird nur als Depth Buffer benutzt
    info.width = w;                                           // genau so gross wie das Bild
    info.height = h;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;

    depth = SDL_CreateGPUTexture(device, &info);
    depthW = w;
    depthH = h;
    if (!depth) SDL_Log("Depth Buffer: %s", SDL_GetError());
    return depth != nullptr;
}

bool Gpu::getPic() {
    // screen ist bei minimiertem Fenster nullptr, dann nicht zeichnen
    Uint32 w = 0, h = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &screen, &w, &h) || !screen) return false;

    // Erster Frame oder Fenster veraendert: Depth Buffer in neuer Groesse
    if (!depth || w != depthW || h != depthH) return createDepth(w, h);
    return true;
}

void Gpu::beginPass(SDL_FColor color) {
    SDL_GPUColorTargetInfo target = {};
    target.texture = screen;                  // worauf gemalt wird
    target.clear_color = color;               // Hintergrundfarbe
    target.load_op = SDL_GPU_LOADOP_CLEAR;    // am Anfang: alles füllen
    target.store_op = SDL_GPU_STOREOP_STORE;  // am Ende: Ergebnis behalten

    SDL_GPUDepthStencilTargetInfo depthTarget = {};
    depthTarget.texture = depth;
    depthTarget.clear_depth = 1.0f;                       // 1 = ganz weit weg
    depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;           // jeden Frame neu anfangen
    depthTarget.store_op = SDL_GPU_STOREOP_DONT_CARE;     // nach dem Frame nicht mehr noetig
    depthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;   // Stencil benutzen wir nicht
    depthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

    pass = SDL_BeginGPURenderPass(cmd, &target, 1, &depthTarget);
    SDL_BindGPUGraphicsPipeline(pass, pipeline);   // diese Shader benutzen
}

void Gpu::draw(const Mesh& mesh, const glm::mat4& mvp) {
    draw(mesh, white, mvp);
}

void Gpu::draw(const Object& obj, const glm::mat4& viewProj) {
    if (!obj.mesh) return;                                   // ein Object ohne Form gibt es nicht zu sehen
    const Texture& tex = obj.texture ? *obj.texture : white; // keine Textur = weisse Ersatztextur
    draw(*obj.mesh, tex, viewProj * obj.transform.matrix());
}

void Gpu::draw(const Mesh& mesh, const Texture& tex, const glm::mat4& mvp) {
    // Uniform gilt fuer alle folgenden Draws, deshalb pro Objekt neu schicken
    SDL_PushGPUVertexUniformData(cmd, 0, glm::value_ptr(mvp), sizeof(mvp));
    tex.bind(pass);                                // diese Textur benutzen
    mesh.draw(pass);                               // diese Form zeichnen
}

void Gpu::endPass() {
    SDL_EndGPURenderPass(pass);
    pass = nullptr;
}

bool Gpu::subGpu() {
    return SDL_SubmitGPUCommandBuffer(cmd);   // ab zur GPU
}
