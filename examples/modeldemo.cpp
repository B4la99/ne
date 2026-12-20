#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/camera.hpp"
#include "render/object.hpp"
#include "render/shapes.hpp"
#include "assets/model.hpp"
#include <vector>


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts (Window zuerst anlegen, Gpu danach, dann Ressourcen)
    Window window;
    window.setAll("modell", 1280, 720, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;

    // Modell aus der Datei. Ein anderes Modell testen: Pfad aendern oder als Argument uebergeben
    // (Pfad ab dem Ordner der .exe, z.B. assets/mein_modell.glb)
    const char* file = (argc > 1) ? argv[1] : "assets/figur.glb";
    Model model;
    if (!model.load(gpu.getDevice(), file)) return 1;

    // Boden wie in camdemo
    Mesh quad;
    if (!quad.create(gpu.getDevice(), quadData(20.0f))) return 1;
    Texture tex;
    if (!tex.load(gpu.getDevice(), "assets/test.png", false)) return 1;

    std::vector<Object> world;

    Object floor;
    floor.mesh = &quad;
    floor.texture = &tex;
    floor.transform.pos = glm::vec3(0.0f, 0.0f, 0.0f);
    floor.transform.rot.x = -glm::half_pi<float>();
    floor.transform.scale = glm::vec3(40.0f, 40.0f, 1.0f);
    world.push_back(floor);

    // Das Modell mehrfach in die Welt stellen: ein Mesh, viele Objects (nichts wird kopiert)
    for (int i = -2; i <= 2; i++) {
        Object o;
        o.mesh = model.mesh();
        o.texture = model.texture();            // nullptr, wenn das Modell keine Textur hat -> weisse Textur
        o.transform.pos = glm::vec3(i * 2.5f, 0.0f, 0.0f);
        o.transform.rot.y = i * 0.4f;
        world.push_back(o);
    }
    size_t spinnerId = 3;                       // die mittlere Figur (Platz 0 = Boden, 1..5 = Figuren)

    Camera cam;
    cam.setPosition(glm::vec3(0.0f, 2.0f, 8.0f));

    bool captured = true;
    SDL_SetWindowRelativeMouseMode(window.handle(), captured);

    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (input.pressed(SDL_SCANCODE_ESCAPE)) return false;
        if (input.pressed(SDL_SCANCODE_TAB)) {
            captured = !captured;
            SDL_SetWindowRelativeMouseMode(window.handle(), captured);
        }
        if (captured) cam.look(input.mouseX(), input.mouseY());

        float fwd  = (input.down(SDL_SCANCODE_W) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_S) ? 1.0f : 0.0f);
        float side = (input.down(SDL_SCANCODE_D) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_A) ? 1.0f : 0.0f);
        float lift = (input.down(SDL_SCANCODE_SPACE) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_LCTRL) ? 1.0f : 0.0f);
        float boost = input.down(SDL_SCANCODE_LSHIFT) ? 3.0f : 1.0f;
        cam.move(fwd, side, lift, dt * boost);

        world[spinnerId].transform.rot.y += dt;     // mittlere Figur dreht sich

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;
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
