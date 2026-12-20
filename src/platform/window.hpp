#pragma once
#include <SDL3/SDL.h>
#include <string>

class Window {
public:
    Window() = default;
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool init();
    SDL_Window* handle() const { return window; }   // für den Renderer

    // Setter wirken nur vor init()
    void setName(const std::string& newName);
    void setWidth(int width);
    void setHeight(int height);
    void setUF(SDL_WindowFlags flags);
    void setAll(const std::string& newName, int width, int height, SDL_WindowFlags flags);

private:
    bool autoreso();   // w und h vom Display, falls 0

    std::string name = "default";
    int w = 0;
    int h = 0;
    SDL_WindowFlags uf = 0;
    SDL_Window* window = nullptr;
};
