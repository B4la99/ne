#include "gamelib/gui.hpp"
#include <cstdio>
#include <algorithm>

// Farben (r, g, b, a)
static const glm::vec4 C_PANEL (0.08f, 0.09f, 0.12f, 0.88f);   // a < 1: durchsichtig, man sieht die 3D-Welt dahinter
static const glm::vec4 C_TITLE (0.16f, 0.30f, 0.55f, 0.95f);
static const glm::vec4 C_BTN   (0.25f, 0.27f, 0.34f, 1.0f);
static const glm::vec4 C_HOVER (0.34f, 0.38f, 0.50f, 1.0f);
static const glm::vec4 C_PRESS (0.15f, 0.45f, 0.80f, 1.0f);
static const glm::vec4 C_TEXT  (1.0f, 1.0f, 1.0f, 1.0f);
static const glm::vec4 C_FRAME (0.50f, 0.55f, 0.65f, 1.0f);
static const glm::vec4 C_ON    (0.30f, 0.80f, 0.45f, 1.0f);


bool Gui::hit(float x, float y, float w, float h) const{
    return mx >= x && mx < x + w && my >= y && my < y + h;
}


void Gui::begin(float mouseX, float mouseY, bool isDown){
    prevDown = down;            // letzter Stand merken, dann den neuen uebernehmen
    mx = mouseX;
    my = mouseY;
    down = isDown;
    idCounter = 0;
    overGui = false;
    // Festgehalten wird erst losgelassen, wenn die Taste in zwei Frames hintereinander oben war.
    // So sieht ein Widget noch im Loslass-Frame, dass es festgehalten war (= Klick).
    if(!down && !prevDown) active = 0;
}


void Gui::panel(const std::string& title, float x, float y, float w, float h){
    px = x; py = y; pw = w;
    if(hit(x, y, w, h)) overGui = true;

    draw.rect(x, y, w, h, C_PANEL);
    draw.rect(x, y, w, TITLE, C_TITLE);
    draw.text(x + PAD, y + (TITLE - 14.0f) / 2.0f, title, C_TEXT, TEXT);
    draw.rectOutline(x, y, w, h, 2.0f, C_FRAME);

    cy = y + TITLE + PAD;       // hier faengt die erste Zeile an
}


void Gui::label(const std::string& text){
    draw.text(px + PAD, cy + (ROW - 14.0f) / 2.0f, text, C_TEXT, TEXT);
    cy += ROW + GAP;
}


bool Gui::button(const std::string& text){
    int id = ++idCounter;
    float x = px + PAD, w = pw - 2 * PAD;
    bool hover = hit(x, cy, w, ROW);

    // Maustaste gerade runtergegangen, auf dem Button: festhalten
    if(hover && down && !prevDown) active = id;
    // Klick = Taste wird ueber dem Button losgelassen, und er war festgehalten
    bool clicked = (active == id) && !down && prevDown && hover;
    if(clicked) active = 0;
    bool pressed = (active == id) && down;

    draw.rect(x, cy, w, ROW, pressed ? C_PRESS : (hover ? C_HOVER : C_BTN));
    draw.rectOutline(x, cy, w, ROW, 1.0f, C_FRAME);
    // Text mittig
    float tw = draw.textWidth(text, TEXT);
    draw.text(x + (w - tw) / 2.0f, cy + (ROW - 14.0f) / 2.0f, text, C_TEXT, TEXT);

    cy += ROW + GAP;
    return clicked;
}


bool Gui::checkbox(const std::string& text, bool& value){
    int id = ++idCounter;
    float x = px + PAD, w = pw - 2 * PAD;
    bool hover = hit(x, cy, w, ROW);

    if(hover && down && !prevDown) active = id;
    bool clicked = (active == id) && !down && prevDown && hover;
    if(clicked){ value = !value; active = 0; }

    float box = ROW - 8.0f;                         // Kaestchen, quadratisch
    float by = cy + 4.0f;
    draw.rect(x, by, box, box, hover ? C_HOVER : C_BTN);
    draw.rectOutline(x, by, box, box, 2.0f, C_FRAME);
    if(value) draw.rect(x + 5.0f, by + 5.0f, box - 10.0f, box - 10.0f, C_ON);   // Haken = gefuelltes Quadrat
    draw.text(x + box + 10.0f, cy + (ROW - 14.0f) / 2.0f, text, C_TEXT, TEXT);

    cy += ROW + GAP;
    return clicked;
}


bool Gui::slider(const std::string& text, float& value, float minV, float maxV){
    int id = ++idCounter;
    float x = px + PAD, w = pw - 2 * PAD;

    // Zeile 1: Name und Wert als Text, Zeile 2: der Balken
    char num[32];
    std::snprintf(num, sizeof(num), "%.2f", value);
    draw.text(x, cy + 2.0f, text + ": " + num, C_TEXT, TEXT);
    float barY = cy + 22.0f, barH = 16.0f;
    bool hover = hit(x, barY, w, barH);

    if(hover && down && !prevDown) active = id;

    bool changed = false;
    if(active == id && down){
        // Maus-x in 0..1 umrechnen, dann in den Wertebereich
        float t = std::clamp((mx - x) / w, 0.0f, 1.0f);
        float nv = minV + t * (maxV - minV);
        changed = (nv != value);
        value = nv;
    }

    float t = (maxV > minV) ? std::clamp((value - minV) / (maxV - minV), 0.0f, 1.0f) : 0.0f;
    draw.rect(x, barY, w, barH, C_BTN);
    draw.rect(x, barY, w * t, barH, (active == id) ? C_PRESS : C_ON);   // gefuellter Teil
    draw.rectOutline(x, barY, w, barH, 1.0f, C_FRAME);

    cy += 42.0f + GAP;
    return changed;
}
