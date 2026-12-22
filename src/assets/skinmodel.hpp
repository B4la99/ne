#pragma once
#include <SDL3/SDL.h>
#include "render/skinmesh.hpp"
#include "render/texture.hpp"
#include "anim/skeleton.hpp"


// Ein Modell mit Skelett und Animationen aus einer glTF-Datei (.glb oder .gltf).
//
// Was passiert beim Laden:
//   - Es wird die ERSTE Skin der Datei benutzt (= ein Skelett). Alle Meshes, die diese Skin tragen,
//     werden zu EINEM SkinnedMesh zusammengefasst. Die Node-Matrix dieser Meshes wird ignoriert
//     (so verlangt es glTF: bei einem Skin bewegen nur die Joints das Mesh).
//   - Skelett: Joint-Hierarchie, Ruhepose und Inverse-Bind-Matrizen -> anim().skeleton
//   - Animationen: alle Clips der Datei mit Keyframes fuer Position, Rotation und Skalierung
//     der Joints -> anim().clips. Channels, die keinen Joint bewegen (z.B. Kamera, Morph Weights), werden uebersprungen.
//   - Textur: Basisfarben-Textur des ersten Materials, das eine hat (wie bei Model).
//
// Grenzen: hoechstens MAX_BONES (64) Joints, hoechstens 4 Joints pro Ecke (JOINTS_0/WEIGHTS_0),
// hoechstens 65535 Vertices. Interpolation: LINEAR und STEP. CUBICSPLINE wird wie LINEAR behandelt
// (nur die Keyframe-Werte, ohne Tangenten). Ein Modell ohne Skin gehoert zu Model, nicht hierher.
//
// Benutzung:  SkinnedModel m;  m.load(gpu.getDevice(), "assets/skin.glb");
//             Animator a;  a.setData(&m.anim());  a.play("bend");
//             SkinnedObject o;  o.mesh = m.mesh();  o.texture = m.texture();  o.bones = &a.bones();
// WICHTIG: SkinnedModel muss vor SDL_DestroyGPUDevice sterben -> in main NACH Gpu anlegen.
class SkinnedModel{

    public:

        SkinnedModel() = default;

        // Kopieren verboten (Mesh und Texture besitzen GPU-Ressourcen)
        SkinnedModel(const SkinnedModel&) = delete;
        SkinnedModel& operator=(const SkinnedModel&) = delete;

        // file = Pfad ab dem Ordner der .exe. Gibt false zurueck und schreibt den Grund ins Log, wenn etwas nicht klappt.
        bool load(SDL_GPUDevice* dev, const char* file, bool smooth = false);

        const SkinnedMesh* mesh() const { return &meshObj; }
        const Texture* texture() const { return hasTexture ? &texObj : nullptr; }
        const AnimData& anim() const { return animData; }       // Skelett + Clips, fuer den Animator

    private:

        //Private Variable
        SkinnedMesh meshObj;
        Texture texObj;
        bool hasTexture = false;
        AnimData animData;

};
