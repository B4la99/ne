#pragma once
#include <SDL3/SDL.h>
#include <array>

class Input {
public:
    void beginFrame();                        // vor den Events
    void handleEvent(const SDL_Event& e);     // für jedes Event

    bool down(SDL_Scancode key) const { return held[key]; }
    bool pressed(SDL_Scancode key) const { return justPressed[key]; }
    bool released(SDL_Scancode key) const { return justReleased[key]; }

    bool mouseDown(int button) const { return SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_MASK(button); }
    // Mausposition im Fenster in Pixeln (0,0 = oben links). Fuer GUI und Klicks.
    float mousePosX() const { float x = 0.0f; SDL_GetMouseState(&x, nullptr); return x; }
    float mousePosY() const { float y = 0.0f; SDL_GetMouseState(nullptr, &y); return y; }

    float mouseX() const { return dx; }       // Bewegung in diesem Frame
    float mouseY() const { return dy; }

private:
    std::array<bool, SDL_SCANCODE_COUNT> held{};
    std::array<bool, SDL_SCANCODE_COUNT> justPressed{};
    std::array<bool, SDL_SCANCODE_COUNT> justReleased{};
    float dx = 0.0f;
    float dy = 0.0f;
};
