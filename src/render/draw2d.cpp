#include "render/draw2d.hpp"
#include "render/gpu.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstddef>      // offsetof
#include <cmath>
#include <stb_easy_font.h>      // Header-Library: kleine eingebaute Schrift (nur Header, kein IMPLEMENTATION noetig)


bool Draw2D::create(Gpu& gpu){

    if(device || !gpu.getDevice()) return false;        // nur einmal
    device = gpu.getDevice();

    // 1. Pipeline: wie bei 3D, aber Blending an und kein Depth Test
    SDL_GPUShader* vert = loadShader(device, "ui.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, 1, 0);
    SDL_GPUShader* frag = loadShader(device, "ui.frag.spv", SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 1);

    if(vert && frag){
        SDL_GPUColorTargetDescription color = {};
        color.format = gpu.getColorFormat();
        // Blending: neu = Quelle * Alpha + Hintergrund * (1 - Alpha). So wird Durchsichtiges gemischt.
        color.blend_state.enable_blend = true;
        color.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        color.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        color.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        color.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        color.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        color.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

        SDL_GPUGraphicsPipelineCreateInfo info = {};
        info.vertex_shader = vert;
        info.fragment_shader = frag;
        info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        info.target_info.color_target_descriptions = &color;
        info.target_info.num_color_targets = 1;

        SDL_GPUVertexBufferDescription bufDesc = {};
        bufDesc.slot = 0;
        bufDesc.pitch = sizeof(Vertex2D);
        bufDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute attr[3] = {
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex2D, x)},   // Position
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex2D, u)},   // Textur-Koordinate
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Vertex2D, r)},   // Farbe mit Alpha
        };
        info.vertex_input_state.vertex_buffer_descriptions = &bufDesc;
        info.vertex_input_state.num_vertex_buffers = 1;
        info.vertex_input_state.vertex_attributes = attr;
        info.vertex_input_state.num_vertex_attributes = 3;

        // Der Render Pass hat einen Depth Buffer, also muss die Pipeline dasselbe Format angeben.
        // Benutzt wird er aber nicht: kein Test, kein Schreiben (alles = false von {}).
        info.target_info.has_depth_stencil_target = true;
        info.target_info.depth_stencil_format = gpu.getDepthFormat();

        info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;   // 2D hat keine Rueckseite

        pipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    }
    if(vert) SDL_ReleaseGPUShader(device, vert);
    if(frag) SDL_ReleaseGPUShader(device, frag);
    if(!pipeline){
        SDL_Log("Draw2D Pipeline: %s", SDL_GetError());
        destroy();
        return false;
    }

    // 2. Buffer. Der Vertex Buffer ist gross genug fuer MAX_QUADS, der Transfer Buffer auch.
    Uint32 vSize = MAX_QUADS * 4 * sizeof(Vertex2D);
    Uint32 iSize = MAX_QUADS * 6 * sizeof(Uint16);

    SDL_GPUBufferCreateInfo vInfo = {};
    vInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vInfo.size = vSize;
    vertexBuffer = SDL_CreateGPUBuffer(device, &vInfo);

    SDL_GPUBufferCreateInfo iInfo = {};
    iInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    iInfo.size = iSize;
    indexBuffer = SDL_CreateGPUBuffer(device, &iInfo);

    SDL_GPUTransferBufferCreateInfo tInfo = {};
    tInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tInfo.size = vSize > iSize ? vSize : iSize;             // wird fuer beides benutzt
    transfer = SDL_CreateGPUTransferBuffer(device, &tInfo);

    if(!vertexBuffer || !indexBuffer || !transfer){
        SDL_Log("Draw2D Buffer: %s", SDL_GetError());
        destroy();
        return false;
    }

    // 3. Index Buffer einmal fuellen. Jedes Rechteck: Ecken 0,1,2 und 2,3,0 (je +4 pro Rechteck).
    //    Ecken: 0 = oben links, 1 = oben rechts, 2 = unten rechts, 3 = unten links.
    std::vector<Uint16> indices;
    indices.reserve(MAX_QUADS * 6);
    for(Uint32 q = 0; q < MAX_QUADS; q++){
        Uint16 b = (Uint16)(q * 4);
        indices.insert(indices.end(), {b, (Uint16)(b + 1), (Uint16)(b + 2), (Uint16)(b + 2), (Uint16)(b + 3), b});
    }
    void* map = SDL_MapGPUTransferBuffer(device, transfer, false);
    SDL_GPUCommandBuffer* cmd = map ? SDL_AcquireGPUCommandBuffer(device) : nullptr;
    if(!cmd){
        SDL_Log("Draw2D Index Upload: %s", SDL_GetError());
        if(map) SDL_UnmapGPUTransferBuffer(device, transfer);
        destroy();
        return false;
    }
    SDL_memcpy(map, indices.data(), iSize);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation src = {transfer, 0};
    SDL_GPUBufferRegion dst = {indexBuffer, 0, iSize};
    SDL_UploadToGPUBuffer(copy, &src, &dst, false);
    SDL_EndGPUCopyPass(copy);
    if(!SDL_SubmitGPUCommandBuffer(cmd)){
        SDL_Log("Draw2D Index Upload: %s", SDL_GetError());
        destroy();
        return false;
    }

    // 4. Weisse Textur fuer Rechtecke und Text
    const Uint8 whitePixel[4] = {255, 255, 255, 255};
    if(!white.create(device, 1, 1, whitePixel)){
        destroy();
        return false;
    }

    verts.reserve(MAX_QUADS * 4);
    return true;
}


void Draw2D::destroy(){
    if(!device) return;
    white.destroy();
    if(transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if(indexBuffer) SDL_ReleaseGPUBuffer(device, indexBuffer);
    if(vertexBuffer) SDL_ReleaseGPUBuffer(device, vertexBuffer);
    if(pipeline) SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
    transfer = nullptr;
    indexBuffer = nullptr;
    vertexBuffer = nullptr;
    pipeline = nullptr;
    device = nullptr;
}


void Draw2D::begin(float w, float h){
    verts.clear();
    batches.clear();
    // Pixel -> Bildschirm: links = 0, rechts = w, OBEN = 0, unten = h
    proj = glm::ortho(0.0f, w, h, 0.0f, -1.0f, 1.0f);
}


void Draw2D::quad(const Texture* tex, float x, float y, float w, float h,
                  float u0, float v0, float u1, float v1, const glm::vec4& c){

    if(verts.size() + 4 > MAX_QUADS * 4){
        if(!warned) SDL_Log("Draw2D: mehr als %u Rechtecke pro Frame, der Rest wird nicht gezeichnet", MAX_QUADS);
        warned = true;
        return;
    }

    // 4 Ecken: oben links, oben rechts, unten rechts, unten links
    verts.push_back({x,     y,     u0, v0, c.r, c.g, c.b, c.a});
    verts.push_back({x + w, y,     u1, v0, c.r, c.g, c.b, c.a});
    verts.push_back({x + w, y + h, u1, v1, c.r, c.g, c.b, c.a});
    verts.push_back({x,     y + h, u0, v1, c.r, c.g, c.b, c.a});

    // Gleiche Textur wie der letzte Draw Call? Dann einfach 6 Indices dranhaengen
    if(!batches.empty() && batches.back().tex == tex){
        batches.back().indexCount += 6;
    }else{
        Uint32 first = batches.empty() ? 0 : batches.back().firstIndex + batches.back().indexCount;
        batches.push_back({tex, first, 6});
    }
}


void Draw2D::rect(float x, float y, float w, float h, const glm::vec4& color){
    quad(&white, x, y, w, h, 0, 0, 1, 1, color);
}


void Draw2D::rectOutline(float x, float y, float w, float h, float t, const glm::vec4& color){
    rect(x,         y,         w, t,           color);   // oben
    rect(x,         y + h - t, w, t,           color);   // unten
    rect(x,         y + t,     t, h - 2 * t,   color);   // links
    rect(x + w - t, y + t,     t, h - 2 * t,   color);   // rechts
}


void Draw2D::image(const Texture& tex, float x, float y, float w, float h, const glm::vec4& tint){
    quad(&tex, x, y, w, h, 0, 0, 1, 1, tint);
}


void Draw2D::imageRegion(const Texture& tex, float x, float y, float w, float h,
                         float u0, float v0, float u1, float v1, const glm::vec4& tint){
    quad(&tex, x, y, w, h, u0, v0, u1, v1, tint);
}


// Nur ASCII erlaubt: stb_easy_font liest ein Array mit Index (Zeichen - 32), fremde Zeichen waeren ein Absturz.
static std::string cleanText(const std::string& in){
    std::string out = in;
    for(char& c : out)
        if(c != '\n' && (c < 32 || c > 126)) c = '?';
    return out;
}


float Draw2D::textWidth(const std::string& str, float scale) const{
    std::string s = cleanText(str);
    return (float)stb_easy_font_width(s.data()) * scale;
}


float Draw2D::textHeight(const std::string& str, float scale) const{
    std::string s = cleanText(str);
    return (float)stb_easy_font_height(s.data()) * scale;
}


void Draw2D::text(float x, float y, const std::string& str, const glm::vec4& color, float scale){

    std::string s = cleanText(str);
    if(s.empty()) return;

    // stb_easy_font schreibt Rechtecke: je 4 Ecken a 16 Bytes (x, y, z als float + 4 Bytes Farbe).
    // Pro Zeichen sind es hoechstens ca. 12 Rechtecke, davon rechnen wir grosszuegig.
    struct StbVert { float x, y, z; unsigned char c[4]; };
    std::vector<StbVert> buf(s.size() * 12 * 4 + 4);
    int quads = stb_easy_font_print(0, 0, s.data(), nullptr, buf.data(), (int)(buf.size() * sizeof(StbVert)));

    for(int q = 0; q < quads; q++){
        const StbVert* v = &buf[q * 4];
        // Die 4 Ecken bilden ein Rechteck: kleinster und groesster Wert genuegt
        float x0 = v[0].x, x1 = v[0].x, y0 = v[0].y, y1 = v[0].y;
        for(int i = 1; i < 4; i++){
            x0 = std::fmin(x0, v[i].x); x1 = std::fmax(x1, v[i].x);
            y0 = std::fmin(y0, v[i].y); y1 = std::fmax(y1, v[i].y);
        }
        rect(x + x0 * scale, y + y0 * scale, (x1 - x0) * scale, (y1 - y0) * scale, color);
    }
}


void Draw2D::upload(Gpu& gpu){

    if(verts.empty()) return;
    Uint32 bytes = (Uint32)(verts.size() * sizeof(Vertex2D));

    // cycle = true: ist der Buffer noch von letztem Frame in Benutzung, gibt SDL einen frischen
    // (sonst muesste die CPU warten)
    void* map = SDL_MapGPUTransferBuffer(device, transfer, true);
    if(!map){
        SDL_Log("Draw2D Map: %s", SDL_GetError());
        verts.clear();
        batches.clear();      // nichts zeichnen, statt kaputte Daten
        return;
    }
    SDL_memcpy(map, verts.data(), bytes);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(gpu.getCmd());
    SDL_GPUTransferBufferLocation src = {transfer, 0};
    SDL_GPUBufferRegion dst = {vertexBuffer, 0, bytes};
    SDL_UploadToGPUBuffer(copy, &src, &dst, true);
    SDL_EndGPUCopyPass(copy);
}


void Draw2D::draw(Gpu& gpu){

    if(batches.empty()) return;
    SDL_GPURenderPass* pass = gpu.getPass();

    gpu.usePipeline(pipeline);                          // ab hier 2D-Shader (Gpu merkt es sich: danach darf wieder 3D kommen)

    SDL_GPUBufferBinding vBind = {vertexBuffer, 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vBind, 1);
    SDL_GPUBufferBinding iBind = {indexBuffer, 0};
    SDL_BindGPUIndexBuffer(pass, &iBind, SDL_GPU_INDEXELEMENTSIZE_16BIT);

    SDL_PushGPUVertexUniformData(gpu.getCmd(), 0, glm::value_ptr(proj), sizeof(proj));

    for(const Batch& b : batches){
        b.tex->bind(pass);                              // Bild dieses Draw Calls
        SDL_DrawGPUIndexedPrimitives(pass, b.indexCount, 1, b.firstIndex, 0, 0);
    }
}
