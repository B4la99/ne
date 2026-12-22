#pragma once
#include <SDL3/SDL.h>
#include <vector>


// Eine Ecke: Position (x,y,z), Farbe (r,g,b), Textur-Koordinate (u,v)
// Farbe = Tönung: weiss (1,1,1) zeigt die Textur unveraendert
// u,v: 0,0 = oben links im Bild, 1,1 = unten rechts
struct Vertex { float x, y, z;  float r, g, b;  float u, v; };

// Die Rohdaten einer Form, noch nicht auf der GPU (siehe shapes.hpp)
struct MeshData{
    std::vector<Vertex> vertices;
    std::vector<Uint16> indices;
};


class Mesh{

    public:

        Mesh() = default;
        ~Mesh();

        // Kopieren verboten, sonst werden die Buffer doppelt freigegeben
        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;

        // Einmal aufrufen: Daten auf die GPU laden
        bool create(SDL_GPUDevice* dev, const std::vector<Vertex>& vertices, const std::vector<Uint16>& indices);

        // Dasselbe mit fertigen Daten, z.B. create(dev, cubeData())
        bool create(SDL_GPUDevice* dev, const MeshData& data);

        // Fuer andere Vertex-Formate (z.B. SkinVertex): rohe Bytes + Indices hochladen.
        // vertexData/vertexBytes = die Ecken so, wie die Pipeline sie lesen soll.
        bool createRaw(SDL_GPUDevice* dev, const void* vertexData, Uint32 vertexBytes, const std::vector<Uint16>& indices);

        // Pro Frame: im Render Pass zeichnen
        void draw(SDL_GPURenderPass* pass) const;

    private:

        //Private Variable
        SDL_GPUDevice* device = nullptr;        // gehört Gpu, wird nur gemerkt
        SDL_GPUBuffer* vertexBuffer = nullptr;  // die Ecken
        SDL_GPUBuffer* indexBuffer = nullptr;   // welche Ecken ein Dreieck sind
        Uint32 indexCount = 0;

};
