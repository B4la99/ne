#include "platform/input.hpp"

void Input::beginFrame() {
    justPressed.fill(false);
    justReleased.fill(false);
    dx = dy = 0.0f;
}

void Input::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        held[e.key.scancode] = true;
        justPressed[e.key.scancode] = true;
    } else if (e.type == SDL_EVENT_KEY_UP) {
        held[e.key.scancode] = false;
        justReleased[e.key.scancode] = true;
    } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
        dx += e.motion.xrel;
        dy += e.motion.yrel;
    }
}
