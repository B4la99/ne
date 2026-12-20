#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/camera.hpp"
#include "render/object.hpp"
#include "render/shapes.hpp"
#include <vector>
#include <cstdlib>


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts.
    // Window zuerst (zuletzt weg), dann Gpu, dann alles, was GPU-Speicher haelt.
    Window window;
    window.setAll("objects", 1280, 720, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;

    // Formen und Bild: je einmal auf die GPU
    Mesh cube, quad;
    if (!cube.create(gpu.getDevice(), cubeData())) return 1;
    if (!quad.create(gpu.getDevice(), quadData(20.0f))) return 1;   // Bild 20 mal wiederholt (Boden)

    Texture tex;
    if (!tex.load(gpu.getDevice(), "assets/test.png", false)) return 1;   // false = harte Pixel

    // Die Welt: eine Liste von Objects. Sie zeigen nur auf Mesh und Textur.
    std::vector<Object> world;

    // Boden: Quad flach hingelegt (-90 Grad um X) und gross gezogen
    Object floor;
    floor.mesh = &quad;
    floor.texture = &tex;
    floor.transform.pos = glm::vec3(0.0f, -0.51f, 0.0f);
    floor.transform.rot.x = -glm::half_pi<float>();
    floor.transform.scale = glm::vec3(40.0f, 40.0f, 1.0f);
    world.push_back(floor);

    // Raster aus Wuerfeln (7 x 7), jeder mit eigener Hoehe
    for (int ix = -3; ix <= 3; ix++) {
        for (int iz = -3; iz <= 3; iz++) {
            Object o;
            o.mesh = &cube;
            o.texture = &tex;
            o.transform.pos = glm::vec3(ix * 2.0f, (std::abs(ix * iz) % 3) * 0.5f, iz * 2.0f);
            world.push_back(o);
        }
    }

    // Ein Wuerfel ueber der Mitte, den wir drehen und der kein Bild hat (nur Farbe)
    Object spinner;
    spinner.mesh = &cube;
    spinner.transform.pos = glm::vec3(0.0f, 2.5f, 0.0f);
    spinner.transform.scale = glm::vec3(1.5f);
    world.push_back(spinner);
    size_t spinnerId = world.size() - 1;        // Platz in der Liste merken

    Camera cam;
    cam.setPosition(glm::vec3(0.0f, 2.0f, 7.0f));

    // Maus fangen: Zeiger verschwindet, es zaehlt nur die Bewegung
    bool captured = true;
    SDL_SetWindowRelativeMouseMode(window.handle(), captured);

    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (input.pressed(SDL_SCANCODE_ESCAPE)) return false;

        // TAB: Maus loslassen / wieder fangen
        if (input.pressed(SDL_SCANCODE_TAB)) {
            captured = !captured;
            SDL_SetWindowRelativeMouseMode(window.handle(), captured);
        }

        // Maus dreht die Kamera (nur wenn gefangen)
        if (captured) cam.look(input.mouseX(), input.mouseY());

        // Tasten -> -1, 0 oder +1 pro Achse. Hier steht die Steuerung, nicht in der Engine.
        float fwd  = (input.down(SDL_SCANCODE_W) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_S) ? 1.0f : 0.0f);
        float side = (input.down(SDL_SCANCODE_D) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_A) ? 1.0f : 0.0f);
        float lift = (input.down(SDL_SCANCODE_SPACE) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_LCTRL) ? 1.0f : 0.0f);
        float boost = input.down(SDL_SCANCODE_LSHIFT) ? 3.0f : 1.0f;   // Shift = schneller
        cam.move(fwd, side, lift, dt * boost);

        // Objekt aendern: einfach in der Liste die Transform-Werte setzen
        world[spinnerId].transform.rot.y += dt;     // 1 Radiant pro Sekunde
        world[spinnerId].transform.rot.x += dt * 0.5f;

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;   // minimiert

        // Kamera-Matrizen einmal pro Frame, gelten fuer alle Objekte
        glm::mat4 viewProj = cam.proj((float)w / (float)h) * cam.view();

        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                gpu.beginPass({0.0f, 0.5f, 0.5f, 1.0f});
                for (const Object& o : world) gpu.draw(o, viewProj);
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;
}
