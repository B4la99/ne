#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/mesh.hpp"
#include <glm/gtc/matrix_transform.hpp>


// Wuerfel: 6 Seiten * 4 Ecken = 24, weil jede Seite eine eigene Farbe hat
// Ecken immer gegen den Uhrzeigersinn (von aussen gesehen)
static const std::vector<Vertex> cubeVertices = {
    // vorne (rot)
    {-0.5f,-0.5f, 0.5f, 1,0,0}, { 0.5f,-0.5f, 0.5f, 1,0,0}, { 0.5f, 0.5f, 0.5f, 1,0,0}, {-0.5f, 0.5f, 0.5f, 1,0,0},
    // hinten (gruen)
    { 0.5f,-0.5f,-0.5f, 0,1,0}, {-0.5f,-0.5f,-0.5f, 0,1,0}, {-0.5f, 0.5f,-0.5f, 0,1,0}, { 0.5f, 0.5f,-0.5f, 0,1,0},
    // rechts (blau)
    { 0.5f,-0.5f, 0.5f, 0,0,1}, { 0.5f,-0.5f,-0.5f, 0,0,1}, { 0.5f, 0.5f,-0.5f, 0,0,1}, { 0.5f, 0.5f, 0.5f, 0,0,1},
    // links (gelb)
    {-0.5f,-0.5f,-0.5f, 1,1,0}, {-0.5f,-0.5f, 0.5f, 1,1,0}, {-0.5f, 0.5f, 0.5f, 1,1,0}, {-0.5f, 0.5f,-0.5f, 1,1,0},
    // oben (lila)
    {-0.5f, 0.5f, 0.5f, 1,0,1}, { 0.5f, 0.5f, 0.5f, 1,0,1}, { 0.5f, 0.5f,-0.5f, 1,0,1}, {-0.5f, 0.5f,-0.5f, 1,0,1},
    // unten (weiss)
    {-0.5f,-0.5f,-0.5f, 1,1,1}, { 0.5f,-0.5f,-0.5f, 1,1,1}, { 0.5f,-0.5f, 0.5f, 1,1,1}, {-0.5f,-0.5f, 0.5f, 1,1,1},
};

// Pro Seite 2 Dreiecke: 0-1-2 und 2-3-0
static const std::vector<Uint16> cubeIndices = {
     0, 1, 2,   2, 3, 0,
     4, 5, 6,   6, 7, 4,
     8, 9,10,  10,11, 8,
    12,13,14,  14,15,12,
    16,17,18,  18,19,16,
    20,21,22,  22,23,20,
};


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts (Mesh -> Gpu -> Window)
    Window window;
    window.setAll("depth", 1280, 720, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;

    Mesh cube;
    if (!cube.create(gpu.getDevice(), cubeVertices, cubeIndices)) return 1;

    float angle = 0.0f;
    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (input.pressed(SDL_SCANCODE_ESCAPE)) return false;
        angle += dt;    // 1 Radiant pro Sekunde

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;   // minimiert

        // Zwei Wuerfel: einer links hinten, einer rechts vorne. Sie ueberlappen sich.
        glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0));
        glm::mat4 modelA = glm::translate(glm::mat4(1.0f), glm::vec3(-0.4f, 0.0f, -0.8f)) * rot;
        glm::mat4 modelB = glm::translate(glm::mat4(1.0f), glm::vec3( 0.4f, 0.0f,  0.3f)) * rot;
        glm::mat4 view = glm::lookAt(glm::vec3(0, 1.2f, 2.2f), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
        glm::mat4 proj = glm::perspective(glm::radians(60.0f), (float)w / (float)h, 0.1f, 100.0f);

        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                gpu.beginPass({0.0f, 0.5f, 0.5f, 1.0f});
                // Absichtlich der hintere zuletzt: ohne Depth Buffer wuerde er den vorderen uebermalen
                gpu.draw(cube, proj * view * modelB);
                gpu.draw(cube, proj * view * modelA);
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;
}
