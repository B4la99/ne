// Skelett-Animation: EIN SkinnedModel, drei Animatoren (jeder mit eigenem Clip, eigener Zeit/Geschwindigkeit).
// Steuerung: WASD + Maus = Kamera, Shift = schneller, Space/Ctrl = hoch/runter, Tab = Maus freigeben,
//            P = Pause, 1 = Clip "bend" fuer alle, 2 = Clip "snap" fuer alle, Esc = Ende
#include "engine.hpp"
#include <vector>
#include <string>
#include <cstdio>


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts (Window zuerst anlegen, Gpu danach, dann Ressourcen)
    Window window;
    window.setAll("skelett", 1280, 720, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;

    Draw2D ui;
    if (!ui.create(gpu)) return 1;

    // Pfad ab dem Ordner der .exe. Eigenes Modell: als Argument uebergeben.
    const char* file = (argc > 1) ? argv[1] : "assets/skin.glb";
    SkinnedModel model;
    if (!model.load(gpu.getDevice(), file)) return 1;

    Mesh quad;
    if (!quad.create(gpu.getDevice(), quadData(20.0f))) return 1;
    Texture tex;
    if (!tex.load(gpu.getDevice(), "assets/test.png", false)) return 1;

    Object floor;
    floor.mesh = &quad;
    floor.texture = &tex;
    floor.transform.rot.x = -glm::half_pi<float>();
    floor.transform.scale = glm::vec3(40.0f, 40.0f, 1.0f);

    // Drei Saeulen nebeneinander: dasselbe Modell, aber jede hat ihren eigenen Animator.
    // Der Animator ist der ganze Zustand: Clip + Zeit. Mehr muesste ein Server nicht speichern.
    const int COUNT = 3;
    Animator animators[COUNT];
    SkinnedObject objs[COUNT];
    const float speeds[COUNT] = {1.0f, 1.0f, 0.4f};
    for (int i = 0; i < COUNT; i++) {
        animators[i].setData(&model.anim());
        if (model.anim().clips.empty()) animators[i].stop();
        else animators[i].play(0, true, speeds[i]);
        objs[i].mesh = model.mesh();
        objs[i].texture = model.texture();
        objs[i].bones = &animators[i].bones();      // Zeiger auf die Matrizen des Animators: immer aktuell
        objs[i].transform.pos = glm::vec3((i - 1) * 2.5f, 0.0f, 0.0f);
    }
    animators[1].setTime(1.0f);                     // die mittlere startet versetzt

    Camera cam;
    cam.setPosition(glm::vec3(0.0f, 2.5f, 9.0f));

    bool captured = true;
    SDL_SetWindowRelativeMouseMode(window.handle(), captured);
    bool paused = false;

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

        if (input.pressed(SDL_SCANCODE_P)) paused = !paused;
        for (int c = 0; c < 2; c++) {
            if (!input.pressed(c == 0 ? SDL_SCANCODE_1 : SDL_SCANCODE_2)) continue;
            for (int i = 0; i < COUNT; i++) animators[i].play(c, true, speeds[i]);
        }
        if (!paused) for (int i = 0; i < COUNT; i++) animators[i].update(dt);

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;
        glm::mat4 viewProj = cam.proj((float)w / (float)h) * cam.view();

        // Text: welcher Clip, welche Zeit
        ui.begin((float)w, (float)h);
        for (int i = 0; i < COUNT; i++) {
            const Animator& a = animators[i];
            char line[128];
            const char* name = a.clip() >= 0 ? model.anim().clips[a.clip()].name.c_str() : "-";
            std::snprintf(line, sizeof(line), "%d: %s  t=%.2f / %.2f  x%.1f", i + 1, name, a.time(), a.duration(), a.speed());
            ui.text(12.0f, 12.0f + i * 24.0f, line, glm::vec4(1, 1, 1, 1));
        }
        ui.text(12.0f, (float)h - 30.0f, paused ? "P = weiter   1/2 = Clip" : "P = Pause   1/2 = Clip", glm::vec4(1, 1, 0.6f, 1));

        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                ui.upload(gpu);                                     // vor beginPass
                gpu.beginPass({0.0f, 0.5f, 0.5f, 1.0f});
                gpu.draw(floor, viewProj);
                for (int i = 0; i < COUNT; i++) gpu.draw(objs[i], viewProj);
                ui.draw(gpu);                                       // 2D zuletzt
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;
}
