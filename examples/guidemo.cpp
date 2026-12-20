#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/camera.hpp"
#include "render/object.hpp"
#include "render/shapes.hpp"
#include "render/draw2d.hpp"
#include "assets/model.hpp"
#include "gamelib/gui.hpp"
#include <vector>
#include <string>
#include <cstdio>


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts. Window, Gpu, dann alles mit GPU-Speicher.
    Window window;
    window.setAll("gui", 1280, 720, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;

    Draw2D ui;                                      // 2D-Zeichnen (Engine)
    if (!ui.create(gpu)) return 1;
    Gui gui(ui);                                    // GUI (gamelib), malt ueber ui

    Model model;
    if (!model.load(gpu.getDevice(), "assets/figur.glb")) return 1;
    Mesh quad;
    if (!quad.create(gpu.getDevice(), quadData(20.0f))) return 1;
    Texture tex;
    if (!tex.load(gpu.getDevice(), "assets/test.png", false)) return 1;

    // Welt: Boden + 5 Figuren (wie modeldemo)
    std::vector<Object> world;
    Object floor;
    floor.mesh = &quad;
    floor.texture = &tex;
    floor.transform.rot.x = -glm::half_pi<float>();
    floor.transform.scale = glm::vec3(40.0f, 40.0f, 1.0f);
    world.push_back(floor);
    for (int i = -2; i <= 2; i++) {
        Object o;
        o.mesh = model.mesh();
        o.texture = model.texture();
        o.transform.pos = glm::vec3(i * 2.5f, 0.0f, 0.0f);
        world.push_back(o);
    }

    Camera cam;
    cam.setPosition(glm::vec3(0.0f, 2.0f, 8.0f));

    // Werte, die das GUI aendert
    bool  spin = true;          // Figuren drehen sich
    float spinSpeed = 1.0f;     // Radiant pro Sekunde
    float fov = 60.0f;          // Grad
    bool  showCrosshair = true;
    bool  quit = false;
    float fps = 0.0f;

    // Maus startet FREI (Zeiger sichtbar), damit man das GUI sofort benutzen kann. TAB = Maus fangen.
    bool captured = false;

    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (quit || input.pressed(SDL_SCANCODE_ESCAPE)) return false;

        if (input.pressed(SDL_SCANCODE_TAB)) {
            captured = !captured;
            SDL_SetWindowRelativeMouseMode(window.handle(), captured);
        }

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;   // minimiert

        // ---- Spiel-Logik ----
        if (captured) cam.look(input.mouseX(), input.mouseY());
        float fwd  = (input.down(SDL_SCANCODE_W) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_S) ? 1.0f : 0.0f);
        float side = (input.down(SDL_SCANCODE_D) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_A) ? 1.0f : 0.0f);
        float lift = (input.down(SDL_SCANCODE_SPACE) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_LCTRL) ? 1.0f : 0.0f);
        cam.move(fwd, side, lift, dt * (input.down(SDL_SCANCODE_LSHIFT) ? 3.0f : 1.0f));
        cam.setFov(fov);

        if (spin) for (size_t i = 1; i < world.size(); i++) world[i].transform.rot.y += dt * spinSpeed;

        if (dt > 0.0f) fps = fps * 0.95f + (1.0f / dt) * 0.05f;     // geglaettet, sonst flackert die Zahl

        // ---- 2D / GUI: nur SAMMELN, gezeichnet wird weiter unten ----
        ui.begin((float)w, (float)h);

        // Mausklicks nur, wenn die Maus frei ist (sonst ist sie "gefangen" fuer die Kamera)
        gui.begin(input.mousePosX(), input.mousePosY(), !captured && input.mouseDown(SDL_BUTTON_LEFT));

        gui.panel("Einstellungen", 20, 20, 280, 360);
        gui.label(std::string("FPS: ") + std::to_string((int)fps));
        gui.checkbox("Figuren drehen", spin);
        gui.slider("Tempo", spinSpeed, 0.0f, 5.0f);
        gui.slider("FOV", fov, 30.0f, 110.0f);
        gui.checkbox("Fadenkreuz", showCrosshair);
        if (gui.button("Kamera zurueck")) {
            cam = Camera();
            cam.setPosition(glm::vec3(0.0f, 2.0f, 8.0f));
        }
        if (gui.button("Beenden")) quit = true;

        // Text und Bilder ohne GUI: HUD
        ui.text(20, (float)h - 30, captured ? "TAB: Maus freigeben" : "TAB: Maus fangen und umsehen (WASD, Shift)",
                glm::vec4(1, 1, 1, 0.9f), 2.0f);

        // Sprite: Bild rechts oben, darunter nur ein Viertel davon (imageRegion), halb durchsichtig
        ui.image(tex, (float)w - 120.0f, 20.0f, 100.0f, 100.0f);
        ui.imageRegion(tex, (float)w - 120.0f, 130.0f, 100.0f, 100.0f, 0.0f, 0.0f, 0.5f, 0.5f,
                       glm::vec4(1, 1, 1, 0.5f));

        // Fadenkreuz in der Mitte (nur wenn die Kamera die Maus hat)
        if (showCrosshair && captured) {
            float cx = w / 2.0f, cy = h / 2.0f;
            ui.rect(cx - 10, cy - 1, 20, 2, glm::vec4(1, 1, 1, 0.9f));
            ui.rect(cx - 1, cy - 10, 2, 20, glm::vec4(1, 1, 1, 0.9f));
        }

        // ---- Zeichnen ----
        glm::mat4 viewProj = cam.proj((float)w / (float)h) * cam.view();
        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                ui.upload(gpu);                                     // VOR beginPass
                gpu.beginPass({0.0f, 0.5f, 0.5f, 1.0f});
                for (const Object& o : world) gpu.draw(o, viewProj);
                ui.draw(gpu);                                       // ZULETZT: 2D liegt oben
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;
}
