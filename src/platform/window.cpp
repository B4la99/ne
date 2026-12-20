#include "platform/window.hpp"

Window::~Window() {
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

bool Window::init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return false;
    }
    if ((w == 0 || h == 0) && !autoreso()) return false;

    window = SDL_CreateWindow(name.c_str(), w, h, uf);
    if (!window) {
        SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
        return false;
    }
    return true;
}

bool Window::autoreso() {
    SDL_Rect area;
    if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) {
        SDL_Log("Display-Abfrage: %s", SDL_GetError());
        return false;
    }
    if (w == 0) w = area.w;
    if (h == 0) h = area.h;
    return true;
}

void Window::setName(const std::string& newName) { name = newName; }
void Window::setWidth(int width) { w = width; }
void Window::setHeight(int height) { h = height; }
void Window::setUF(SDL_WindowFlags flags) { uf = flags; }

void Window::setAll(const std::string& newName, int width, int height, SDL_WindowFlags flags) {
    name = newName;
    w = width;
    h = height;
    uf = flags;
}
