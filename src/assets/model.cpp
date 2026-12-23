#include "assets/model.hpp"
#include <algorithm>
#include "assets/gltf_texture.hpp"
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#define CGLTF_IMPLEMENTATION       // cgltf ist eine Header-Library: genau EINE .cpp bekommt den Code
#include <cgltf.h>


// Liest die Dreiecke EINER Primitive (= ein Stueck Mesh mit einem Material) und haengt sie an out an.
// world = Node-Matrix, die jeden Punkt an seinen Platz im Modell schiebt.
static bool readPrimitive(const cgltf_primitive& prim, const glm::mat4& world, MeshData& out){

    // Nur Dreiecke. (Linien/Punkte kennt die Engine nicht.)
    if(prim.type != cgltf_primitive_type_triangles) return true;       // ueberspringen, kein Fehler

    // Die Attribute heraussuchen: POSITION ist Pflicht, UV und Farbe sind optional
    const cgltf_accessor* pos = nullptr;
    const cgltf_accessor* uv = nullptr;
    const cgltf_accessor* col = nullptr;
    for(cgltf_size i = 0; i < prim.attributes_count; i++){
        const cgltf_attribute& a = prim.attributes[i];
        if(a.type == cgltf_attribute_type_position) pos = a.data;
        // index 0 = erster UV-Satz bzw. erste Farbe (es kann mehrere geben, wir nehmen nur den ersten)
        if(a.type == cgltf_attribute_type_texcoord && a.index == 0) uv = a.data;
        if(a.type == cgltf_attribute_type_color && a.index == 0) col = a.data;
    }
    if(!pos){
        SDL_Log("Modell: Primitive ohne POSITION");
        return false;
    }

    // Materialfarbe (baseColorFactor): wird auf die Vertex-Farbe multipliziert. Ohne Material: weiss.
    // So haben auch Modelle ohne Textur ihre Farbe (die Textur wird spaeter mit der Vertex-Farbe getoent).
    float factor[3] = {1, 1, 1};
    if(prim.material && prim.material->has_pbr_metallic_roughness){
        const float* f = prim.material->pbr_metallic_roughness.base_color_factor;
        factor[0] = f[0]; factor[1] = f[1]; factor[2] = f[2];
    }

    // Die neuen Vertices kommen HINTER die schon vorhandenen -> Offset fuer die Indices merken
    size_t base = out.vertices.size();
    if(base + pos->count > 65535){
        SDL_Log("Modell: mehr als 65535 Vertices (Mesh nutzt Uint16-Indices)");
        return false;
    }

    for(cgltf_size i = 0; i < pos->count; i++){
        Vertex v = {};

        float p[3] = {0, 0, 0};
        cgltf_accessor_read_float(pos, i, p, 3);
        glm::vec4 w = world * glm::vec4(p[0], p[1], p[2], 1.0f);    // Punkt in Modell-Koordinaten
        v.x = w.x; v.y = w.y; v.z = w.z;

        // Ohne UV: 0,0. Ohne Farbe: weiss (= Textur unveraendert)
        float t[2] = {0, 0};
        if(uv) cgltf_accessor_read_float(uv, i, t, 2);
        v.u = t[0]; v.v = t[1];                                     // glTF und Engine: 0,0 = oben links

        float c[4] = {1, 1, 1, 1};
        if(col) cgltf_accessor_read_float(col, i, c, col->type == cgltf_type_vec4 ? 4 : 3);
        v.r = c[0] * factor[0]; v.g = c[1] * factor[1]; v.b = c[2] * factor[2];

        out.vertices.push_back(v);
    }

    // Indices: entweder aus der Datei, oder (ohne Indices) einfach 0,1,2,3,...
    cgltf_size count = prim.indices ? prim.indices->count : pos->count;
    if(count % 3 != 0){
        SDL_Log("Modell: Indexzahl %zu ist nicht durch 3 teilbar", (size_t)count);
        return false;
    }
    // Gespiegelt (negative Skalierung im Node, Determinante < 0): die Spiegelung dreht die Reihenfolge der
    // Dreieck-Ecken um, Vorder- und Rueckseite sind vertauscht, und das Backface-Culling wuerde das Teil von
    // innen zeigen. Deshalb bei jedem Dreieck zwei Indices tauschen (a,b,c -> a,c,b).
    bool mirrored = glm::determinant(glm::mat3(world)) < 0.0f;
    for(cgltf_size i = 0; i < count; i += 3){      // count ist durch 3 teilbar (oben geprueft)
        size_t a = prim.indices ? cgltf_accessor_read_index(prim.indices, i)     : i;
        size_t b = prim.indices ? cgltf_accessor_read_index(prim.indices, i + 1) : i + 1;
        size_t c = prim.indices ? cgltf_accessor_read_index(prim.indices, i + 2) : i + 2;
        if(mirrored) std::swap(b, c);
        out.indices.push_back((Uint16)(base + a));
        out.indices.push_back((Uint16)(base + b));
        out.indices.push_back((Uint16)(base + c));
    }
    return true;
}


// Textur aus einer glTF-Datei: erstes Material mit Basisfarben-Textur (Beschreibung in gltf_texture.hpp)
bool gltfLoadTexture(SDL_GPUDevice* dev, const cgltf_data* data, const char* file, bool smooth, Texture& out){

    const cgltf_image* image = nullptr;
    for(cgltf_size i = 0; i < data->materials_count && !image; i++){
        const cgltf_material& mat = data->materials[i];
        if(mat.has_pbr_metallic_roughness && mat.pbr_metallic_roughness.base_color_texture.texture)
            image = mat.pbr_metallic_roughness.base_color_texture.texture->image;
    }
    if(!image) return false;                        // Modell hat keine Textur: kein Fehler

    bool loaded = false;
    if(image->buffer_view){
        // Bild steckt in der Datei (typisch bei .glb): Bytes der PNG/JPG liegen im Buffer
        const Uint8* bytes = (const Uint8*)image->buffer_view->buffer->data + image->buffer_view->offset;
        loaded = out.loadFromMemory(dev, bytes, image->buffer_view->size, smooth);
    }else if(image->uri && SDL_strncmp(image->uri, "data:", 5) != 0){
        // Bild liegt als eigene Datei neben dem Modell: Pfad relativ zum Modell
        std::string rel = file;
        size_t slash = rel.find_last_of("/\\");
        rel = (slash == std::string::npos ? "" : rel.substr(0, slash + 1));
        std::string uri = image->uri;
        cgltf_decode_uri(uri.data());                  // %20 usw. zurueckwandeln
        loaded = out.load(dev, (rel + uri.c_str()).c_str(), smooth);
    }
    if(!loaded) SDL_Log("Modell '%s': Textur nicht geladen, Modell wird ohne Textur gezeigt", file);
    return loaded;
}


bool Model::load(SDL_GPUDevice* dev, const char* file, bool smooth){

    std::string path = std::string(SDL_GetBasePath()) + file;

    // 1. Datei lesen und den JSON-Teil auswerten (.glb und .gltf gehen beide)
    cgltf_options opt = {};
    cgltf_data* data = nullptr;
    if(cgltf_parse_file(&opt, path.c_str(), &data) != cgltf_result_success){
        SDL_Log("Modell '%s': Datei nicht lesbar oder kein glTF", path.c_str());
        return false;
    }

    // 2. Die Binaerdaten laden (bei .glb schon in der Datei, bei .gltf externe .bin) und pruefen
    if(cgltf_load_buffers(&opt, data, path.c_str()) != cgltf_result_success ||
       cgltf_validate(data) != cgltf_result_success){
        SDL_Log("Modell '%s': Binaerdaten fehlen oder Datei ist ungueltig", path.c_str());
        cgltf_free(data);
        return false;
    }

    // 3. Alle Nodes durchgehen, die ein Mesh tragen
    MeshData md;
    bool ok = true;
    for(cgltf_size n = 0; n < data->nodes_count && ok; n++){
        const cgltf_node& node = data->nodes[n];
        if(!node.mesh) continue;

        // Matrix des Nodes inkl. aller Eltern (cgltf rechnet das aus). 16 floats, spaltenweise = wie glm.
        float m[16];
        cgltf_node_transform_world(&node, m);
        glm::mat4 world = glm::make_mat4(m);

        for(cgltf_size p = 0; p < node.mesh->primitives_count && ok; p++)
            ok = readPrimitive(node.mesh->primitives[p], world, md);
    }
    if(ok && md.vertices.empty()){
        SDL_Log("Modell '%s': enthaelt keine Dreiecke", path.c_str());
        ok = false;
    }

    // 4. Textur: erstes Material mit Basisfarben-Textur
    if(ok) hasTexture = gltfLoadTexture(dev, data, file, smooth, texObj);

    cgltf_free(data);       // alles Gelesene ist jetzt in md / texObj kopiert

    // 5. Auf die GPU hochladen
    if(ok) ok = meshObj.create(dev, md);
    return ok;
}
