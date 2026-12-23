#include "core/mainloop.hpp"
#include <algorithm>

void Mainloop::getTime() {
    Uint64 now = SDL_GetTicksNS();
    dt = (now - last) / 1e9f;
    // Haengt das Programm kurz (Fenster verschoben, Festplatte, Debugger), waere dt sonst riesig:
    // Figuren und Kamera wuerden springen (und spaeter durch Waende). Deshalb hoechstens 0.1 s pro Frame.
    dt = std::min(dt, MAX_DT);
    last = now;
}

void Mainloop::run(const std::function<bool(float, const Input&)>& frame) {
    last = SDL_GetTicksNS();
    bool running = true;

    while (running) {
        getTime();
        input.beginFrame();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            input.handleEvent(e);
        }

        if (running) running = frame(dt, input);
    }
}
