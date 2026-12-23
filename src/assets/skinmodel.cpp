#include "assets/skinmodel.hpp"
#include "assets/gltf_texture.hpp"
#include <string>
#include <cmath>
#include <glm/gtc/type_ptr.hpp>
#include <cgltf.h>          // die Implementierung (CGLTF_IMPLEMENTATION) steht in model.cpp


// Matrix -> Position, Drehung, Groesse. Fuer Nodes, die statt translation/rotation/scale eine "matrix" haben.
// (Ohne Scherung, wie bei glTF ueblich.)
static JointTRS decompose(const glm::mat4& m){
    JointTRS j;
    j.t = glm::vec3(m[3]);
    glm::vec3 c0(m[0]), c1(m[1]), c2(m[2]);
    j.s = glm::vec3(glm::length(c0), glm::length(c1), glm::length(c2));
    // Gespiegelt (Determinante < 0): length() ist immer positiv, also das Vorzeichen in x merken
    if(glm::determinant(glm::mat3(m)) < 0.0f) j.s.x = -j.s.x;
    if(j.s.x != 0.0f) c0 /= j.s.x;
    if(j.s.y != 0.0f) c1 /= j.s.y;
    if(j.s.z != 0.0f) c2 /= j.s.z;
    j.r = glm::normalize(glm::quat_cast(glm::mat3(c0, c1, c2)));
    return j;
}


// Ruhepose eines Nodes (relativ zum Eltern-Node)
static JointTRS nodeTRS(const cgltf_node& n){
    if(n.has_matrix){
        return decompose(glm::make_mat4(n.matrix));
    }
    JointTRS j;
    if(n.has_translation) j.t = glm::vec3(n.translation[0], n.translation[1], n.translation[2]);
    if(n.has_rotation) j.r = glm::normalize(glm::quat(n.rotation[3], n.rotation[0], n.rotation[1], n.rotation[2]));  // xyzw -> wxyz
    if(n.has_scale) j.s = glm::vec3(n.scale[0], n.scale[1], n.scale[2]);
    return j;
}


// Skelett aus der Skin lesen. nodeToJoint[node-Index] = Joint-Index oder -1.
static bool readSkeleton(const cgltf_data* data, const cgltf_skin& skin, Skeleton& sk, std::vector<int>& nodeToJoint){

    size_t n = skin.joints_count;
    if(n == 0 || n > (size_t)MAX_BONES){
        SDL_Log("SkinnedModel: %zu Joints (erlaubt: 1 bis %d)", n, MAX_BONES);
        return false;
    }

    nodeToJoint.assign(data->nodes_count, -1);
    for(size_t j = 0; j < n; j++) nodeToJoint[cgltf_node_index(data, skin.joints[j])] = (int)j;

    sk.names.resize(n);
    sk.parent.assign(n, -1);
    sk.bind.resize(n);
    sk.inverseBind.assign(n, glm::mat4(1.0f));
    sk.outerWorld.assign(n, glm::mat4(1.0f));

    for(size_t j = 0; j < n; j++){
        const cgltf_node* node = skin.joints[j];
        sk.names[j] = node->name ? node->name : "";
        sk.bind[j] = nodeTRS(*node);

        // Nach oben bis zum naechsten Joint laufen. Nodes dazwischen, die keine Joints sind, bewegen sich nicht:
        // ihre Matrizen werden gesammelt (outerWorld), damit die Kette nicht abreisst.
        const cgltf_node* up = node->parent;
        while(up && nodeToJoint[cgltf_node_index(data, up)] < 0){
            float m[16];
            cgltf_node_transform_local(up, m);
            sk.outerWorld[j] = glm::make_mat4(m) * sk.outerWorld[j];
            up = up->parent;
        }
        if(up) sk.parent[j] = nodeToJoint[cgltf_node_index(data, up)];
    }

    // Inverse-Bind-Matrizen. Fehlen sie in der Datei, sind sie laut glTF Einheitsmatrizen.
    if(skin.inverse_bind_matrices){
        if(skin.inverse_bind_matrices->count < n){
            SDL_Log("SkinnedModel: weniger Inverse-Bind-Matrizen (%zu) als Joints (%zu)", (size_t)skin.inverse_bind_matrices->count, n);
            return false;
        }
        for(size_t j = 0; j < n; j++){
            float m[16];
            cgltf_accessor_read_float(skin.inverse_bind_matrices, j, m, 16);
            sk.inverseBind[j] = glm::make_mat4(m);
        }
    }

    // Berechnungsreihenfolge: Eltern vor Kindern. glTF erlaubt jede Reihenfolge der Joints, also sortieren wir
    // mit einfacher Tiefensuche. (Eine Schleife in der Hierarchie ist in glTF verboten, hier aber abgefangen.)
    std::vector<char> state(n, 0);       // 0 = offen, 1 = gerade dabei, 2 = fertig
    std::vector<int> stack;
    for(size_t start = 0; start < n; start++){
        if(state[start] == 2) continue;
        // Kette nach oben bis zu einem fertigen Joint oder zur Wurzel
        int j = (int)start;
        stack.clear();
        while(j >= 0 && state[j] != 2){
            if(state[j] == 1){
                SDL_Log("SkinnedModel: Schleife in der Joint-Hierarchie");
                return false;
            }
            state[j] = 1;
            stack.push_back(j);
            j = sk.parent[j];
        }
        // Von oben (Eltern) nach unten eintragen
        for(size_t k = stack.size(); k-- > 0;){
            sk.order.push_back(stack[k]);
            state[stack[k]] = 2;
        }
    }
    return true;
}


// Dreiecke aller Meshes lesen, die diese Skin tragen.
static bool readSkinPrimitive(const cgltf_primitive& prim, size_t jointCount, SkinMeshData& out){

    if(prim.type != cgltf_primitive_type_triangles) return true;

    const cgltf_accessor *pos = nullptr, *uv = nullptr, *col = nullptr, *jnt = nullptr, *wgt = nullptr;
    for(cgltf_size i = 0; i < prim.attributes_count; i++){
        const cgltf_attribute& a = prim.attributes[i];
        if(a.index != 0) continue;                                  // nur jeweils der erste Satz
        if(a.type == cgltf_attribute_type_position) pos = a.data;
        if(a.type == cgltf_attribute_type_texcoord) uv = a.data;
        if(a.type == cgltf_attribute_type_color) col = a.data;
        if(a.type == cgltf_attribute_type_joints) jnt = a.data;
        if(a.type == cgltf_attribute_type_weights) wgt = a.data;
    }
    if(!pos || !jnt || !wgt){
        SDL_Log("SkinnedModel: Primitive braucht POSITION, JOINTS_0 und WEIGHTS_0");
        return false;
    }

    // Materialfarbe (baseColorFactor) auf die Vertex-Farbe multiplizieren, wie bei Model
    float factor[3] = {1, 1, 1};
    if(prim.material && prim.material->has_pbr_metallic_roughness){
        const float* f = prim.material->pbr_metallic_roughness.base_color_factor;
        factor[0] = f[0]; factor[1] = f[1]; factor[2] = f[2];
    }

    size_t base = out.vertices.size();
    if(base + pos->count > 65535){
        SDL_Log("SkinnedModel: mehr als 65535 Vertices (Mesh nutzt Uint16-Indices)");
        return false;
    }

    for(cgltf_size i = 0; i < pos->count; i++){
        SkinVertex v = {};

        float p[3] = {0, 0, 0};
        cgltf_accessor_read_float(pos, i, p, 3);
        v.x = p[0]; v.y = p[1]; v.z = p[2];             // Positionen bleiben im Mesh-Raum, die Joints bewegen sie

        float t[2] = {0, 0};
        if(uv) cgltf_accessor_read_float(uv, i, t, 2);
        v.u = t[0]; v.v = t[1];

        float c[4] = {1, 1, 1, 1};
        if(col) cgltf_accessor_read_float(col, i, c, col->type == cgltf_type_vec4 ? 4 : 3);
        v.r = c[0] * factor[0]; v.g = c[1] * factor[1]; v.b = c[2] * factor[2];

        cgltf_uint j[4] = {0, 0, 0, 0};
        cgltf_accessor_read_uint(jnt, i, j, 4);         // funktioniert fuer UBYTE und USHORT
        float w[4] = {0, 0, 0, 0};
        cgltf_accessor_read_float(wgt, i, w, 4);        // normalisierte Ganzzahlen werden zu 0..1

        // Gewichte zu Summe 1 machen (Dateien sind oft ungenau). Alles 0 = nur Joint 0 (bleibt in Bind-Pose).
        float sum = w[0] + w[1] + w[2] + w[3];
        if(!(sum > 0.0f)){ w[0] = 1.0f; w[1] = w[2] = w[3] = 0.0f; sum = 1.0f; }
        for(int k = 0; k < 4; k++){
            if(w[k] > 0.0f && j[k] >= jointCount){
                SDL_Log("SkinnedModel: Joint-Index %u existiert nicht (nur %zu Joints)", (unsigned)j[k], jointCount);
                return false;
            }
            v.joints[k] = (Uint8)(j[k] < jointCount ? j[k] : 0);    // ungenutzte Plaetze sicher auf 0
            v.weights[k] = w[k] / sum;
        }
        out.vertices.push_back(v);
    }

    cgltf_size count = prim.indices ? prim.indices->count : pos->count;
    if(count % 3 != 0){
        SDL_Log("SkinnedModel: Indexzahl %zu ist nicht durch 3 teilbar", (size_t)count);
        return false;
    }
    for(cgltf_size i = 0; i < count; i++){
        size_t idx = prim.indices ? cgltf_accessor_read_index(prim.indices, i) : i;
        out.indices.push_back((Uint16)(base + idx));
    }
    return true;
}


// Alle Animationen lesen
static void readAnimations(const cgltf_data* data, const std::vector<int>& nodeToJoint, std::vector<Clip>& clips){

    int skippedChannels = 0;
    bool cubic = false;
    for(cgltf_size a = 0; a < data->animations_count; a++){
        const cgltf_animation& anim = data->animations[a];
        Clip clip;
        clip.name = anim.name ? anim.name : ("clip" + std::to_string(a));

        for(cgltf_size c = 0; c < anim.channels_count; c++){
            const cgltf_animation_channel& ch = anim.channels[c];
            if(!ch.target_node || !ch.sampler) { skippedChannels++; continue; }

            int joint = nodeToJoint[cgltf_node_index(data, ch.target_node)];
            AnimPath path;
            if(ch.target_path == cgltf_animation_path_type_translation) path = AnimPath::Translation;
            else if(ch.target_path == cgltf_animation_path_type_rotation) path = AnimPath::Rotation;
            else if(ch.target_path == cgltf_animation_path_type_scale) path = AnimPath::Scale;
            else { skippedChannels++; continue; }                                   // z.B. Morph Weights
            if(joint < 0){ skippedChannels++; continue; }                           // bewegt keinen Joint dieser Skin

            const cgltf_animation_sampler& s = *ch.sampler;
            size_t keys = s.input->count;
            bool isCubic = s.interpolation == cgltf_interpolation_type_cubic_spline;
            size_t perKey = isCubic ? 3 : 1;                                       // Cubic: Tangente-rein, Wert, Tangente-raus
            if(keys == 0 || s.output->count < keys * perKey){ skippedChannels++; continue; }
            cubic = cubic || isCubic;

            Channel out;
            out.joint = joint;
            out.path = path;
            out.interp = (s.interpolation == cgltf_interpolation_type_step) ? Interp::Step : Interp::Linear;
            int comps = (path == AnimPath::Rotation) ? 4 : 3;
            for(size_t k = 0; k < keys; k++){
                float tm = 0.0f;
                cgltf_accessor_read_float(s.input, k, &tm, 1);
                float v[4] = {0, 0, 0, 1};
                cgltf_accessor_read_float(s.output, k * perKey + (isCubic ? 1 : 0), v, comps);
                out.times.push_back(tm);
                out.values.push_back(glm::vec4(v[0], v[1], v[2], v[3]));
                if(tm > clip.duration) clip.duration = tm;
            }
            clip.channels.push_back(std::move(out));
        }
        clips.push_back(std::move(clip));
    }
    if(skippedChannels) SDL_Log("SkinnedModel: %d Animation-Channels uebersprungen (kein Joint oder nicht unterstuetzt)", skippedChannels);
    if(cubic) SDL_Log("SkinnedModel: CUBICSPLINE wird wie LINEAR behandelt");
}


bool SkinnedModel::load(SDL_GPUDevice* dev, const char* file, bool smooth){

    std::string path = std::string(SDL_GetBasePath()) + file;

    cgltf_options opt = {};
    cgltf_data* data = nullptr;
    if(cgltf_parse_file(&opt, path.c_str(), &data) != cgltf_result_success){
        SDL_Log("SkinnedModel '%s': Datei nicht lesbar oder kein glTF", path.c_str());
        return false;
    }
    if(cgltf_load_buffers(&opt, data, path.c_str()) != cgltf_result_success ||
       cgltf_validate(data) != cgltf_result_success){
        SDL_Log("SkinnedModel '%s': Binaerdaten fehlen oder Datei ist ungueltig", path.c_str());
        cgltf_free(data);
        return false;
    }
    if(data->skins_count == 0){
        SDL_Log("SkinnedModel '%s': keine Skin in der Datei (statische Modelle: Model benutzen)", path.c_str());
        cgltf_free(data);
        return false;
    }
    if(data->skins_count > 1) SDL_Log("SkinnedModel '%s': %zu Skins, benutzt wird nur die erste", path.c_str(), (size_t)data->skins_count);
    const cgltf_skin& skin = data->skins[0];

    // 1. Skelett
    std::vector<int> nodeToJoint;
    AnimData ad;
    bool ok = readSkeleton(data, skin, ad.skeleton, nodeToJoint);

    // 2. Mesh: alle Nodes, die diese Skin benutzen
    SkinMeshData md;
    for(cgltf_size n = 0; n < data->nodes_count && ok; n++){
        const cgltf_node& node = data->nodes[n];
        if(!node.mesh || node.skin != &skin) continue;
        for(cgltf_size p = 0; p < node.mesh->primitives_count && ok; p++)
            ok = readSkinPrimitive(node.mesh->primitives[p], skin.joints_count, md);
    }
    if(ok && md.vertices.empty()){
        SDL_Log("SkinnedModel '%s': kein Mesh benutzt die Skin", path.c_str());
        ok = false;
    }

    // 3. Animationen und Textur
    if(ok){
        readAnimations(data, nodeToJoint, ad.clips);
        hasTexture = gltfLoadTexture(dev, data, file, smooth, texObj);
    }
    cgltf_free(data);

    // 4. Auf die GPU
    if(ok) ok = meshObj.create(dev, md);
    if(ok) animData = std::move(ad);
    return ok;
}
