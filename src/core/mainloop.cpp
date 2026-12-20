#include "core/mainloop.hpp"

void Mainloop::getTime() {
    Uint64 now = SDL_GetTicksNS();
    dt = (now - last) / 1e9f;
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
