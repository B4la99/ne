#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/draw2d.hpp"
#include "audio/sound.hpp"
#include "audio/audio.hpp"
#include "gamelib/gui.hpp"
#include <string>
#include <cstdio>


int main(int argc, char* argv[]) {
    // Reihenfolge wichtig: zerstoert wird rueckwaerts.
    // Window zuerst (zuletzt weg, es ruft SDL_Quit), dann Gpu, Draw2D.
    Window window;
    window.setAll("audio", 900, 560, 0);
    if (!window.init()) return 1;

    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;
    Draw2D ui;
    if (!ui.create(gpu)) return 1;
    Gui gui(ui);

    // Sounds VOR Audio anlegen: dann stirbt Audio zuerst und kein Sound wird freigegeben, waehrend er laeuft.
    Sound beep, click, music;
    if (!beep.load("assets/beep.wav")) return 1;
    if (!click.load("assets/click.wav")) return 1;                      // 22050 Hz: SDL rechnet auf 48000 um
    // Musik: .ogg und .wav gehen beide. Mit Argument kann man eine andere Datei testen.
    const char* musicFile = (argc > 1) ? argv[1] : "assets/music.ogg";
    if (!music.load(musicFile)) return 1;

    // Ohne Audio-Geraet laeuft das Programm trotzdem weiter (nur ohne Ton)
    Audio audio;
    bool audioOk = audio.start();

    float master = 1.0f, sfx = 1.0f, mus = 0.6f;
    audio.setMusicVolume(mus);

    int lastId = 0;             // ID der zuletzt gestarteten Stimme (zeigt isPlaying)
    bool quit = false;

    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (quit || input.pressed(SDL_SCANCODE_ESCAPE)) return false;

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;

        audio.update();         // jeden Frame!

        // ---- Tasten: hier steht die Steuerung, nicht in der Engine ----
        if (input.pressed(SDL_SCANCODE_1)) lastId = audio.play(beep);
        if (input.pressed(SDL_SCANCODE_2)) lastId = audio.play(click, 0.8f);
        if (input.pressed(SDL_SCANCODE_3)) lastId = audio.play(beep, 0.8f, 0.5f + 1.5f * SDL_randf());   // zufaellige Tonhoehe
        if (input.pressed(SDL_SCANCODE_M)) {
            if (audio.isMusicPlaying()) audio.stopMusic(); else audio.playMusic(music);
        }
        if (input.pressed(SDL_SCANCODE_S)) audio.stopAll();

        // ---- GUI ----
        ui.begin((float)w, (float)h);
        gui.begin(input.mousePosX(), input.mousePosY(), input.mouseDown(SDL_BUTTON_LEFT));

        gui.panel("Audio", 20, 20, 400, 520);
        if (!audioOk) gui.label("KEIN AUDIO-GERAET");
        gui.label("Stimmen: " + std::to_string(audio.activeVoices()) +
                  std::string(audio.isMusicPlaying() ? "   Musik: an" : "   Musik: aus"));
        gui.label(std::string("Letzter Sound laeuft: ") + (audio.isPlaying(lastId) ? "ja" : "nein"));
        gui.space();

        if (gui.slider("Master", master, 0.0f, 1.5f)) audio.setMasterVolume(master);
        if (gui.slider("Effekte", sfx, 0.0f, 1.5f)) audio.setSfxVolume(sfx);
        if (gui.slider("Musik", mus, 0.0f, 1.5f)) audio.setMusicVolume(mus);
        gui.space();

        if (gui.button("Beep (1)")) lastId = audio.play(beep);
        if (gui.button("Klick (2)")) lastId = audio.play(click, 0.8f);
        if (gui.button("Beep, zufaellige Hoehe (3)")) lastId = audio.play(beep, 0.8f, 0.5f + 1.5f * SDL_randf());
        if (gui.button(audio.isMusicPlaying() ? "Musik stoppen (M)" : "Musik starten (M)")) {
            if (audio.isMusicPlaying()) audio.stopMusic(); else audio.playMusic(music);
        }
        if (gui.button("Alles stoppen (S)")) audio.stopAll();
        if (gui.button("Beenden")) quit = true;

        // Rechts: Hilfe
        ui.text(450, 30, "Tasten:", glm::vec4(1, 1, 1, 1), 2.0f);
        ui.text(450, 60, "1  Beep\n2  Klick\n3  Beep mit\n   zufaelliger Hoehe\nM  Musik an/aus\nS  alles stoppen\nESC beenden",
                glm::vec4(0.85f, 0.9f, 1.0f, 1), 2.0f);
        ui.text(450, 250, "Tipp: mehrmals schnell 1\ndruecken: die Beeps\nlaufen gleichzeitig.",
                glm::vec4(0.7f, 0.7f, 0.7f, 1), 2.0f);

        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                ui.upload(gpu);
                gpu.beginPass({0.05f, 0.07f, 0.12f, 1.0f});
                ui.draw(gpu);
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;     // Destruktoren in umgekehrter Reihenfolge: audio, music/click/beep, gui, ui, gpu, window
}
