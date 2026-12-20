#pragma once
#include <SDL3/SDL.h>
#include "render/mesh.hpp"
#include "render/texture.hpp"


// Ein geladenes 3D-Modell aus einer glTF-Datei (.glb oder .gltf).
//
// Was passiert beim Laden:
//   - ALLE Meshes der Datei werden zu EINEM Mesh zusammengefasst. Die Position jedes Nodes
//     (verschieben/drehen/skalieren, auch verschachtelt) wird dabei schon eingerechnet.
//   - Die Textur ist die Basisfarben-Textur des ersten Materials, das eine hat.
//
// Was (noch) NICHT unterstuetzt wird: Normalen/Licht, Animation, Skelette, mehrere Texturen
// oder Materialien pro Modell, Base-Color-Faktor. Das Modell zeigt Textur * Vertex-Farbe.
//
// Benutzung:  Model m;  m.load(gpu.getDevice(), "assets/figur.glb");
//             Object o; o.mesh = m.mesh(); o.texture = m.texture();
// WICHTIG: Model muss vor SDL_DestroyGPUDevice sterben -> in main NACH Gpu anlegen.
class Model{

    public:

        Model() = default;

        // Kopieren verboten (Mesh und Texture besitzen GPU-Ressourcen)
        Model(const Model&) = delete;
        Model& operator=(const Model&) = delete;

        // file = Pfad ab dem Ordner der .exe. smooth = Textur weich (true) oder Pixel-Look (false).
        // Gibt false zurueck und schreibt den Grund ins Log, wenn etwas nicht klappt.
        bool load(SDL_GPUDevice* dev, const char* file, bool smooth = false);

        // Fuer Object::mesh / Object::texture. texture() ist nullptr, wenn das Modell keine hat.
        const Mesh* mesh() const { return &meshObj; }
        const Texture* texture() const { return hasTexture ? &texObj : nullptr; }

    private:

        //Private Variable
        Mesh meshObj;               // alle Dreiecke des Modells
        Texture texObj;             // Basisfarben-Textur (nur gueltig wenn hasTexture)
        bool hasTexture = false;

};
