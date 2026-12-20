#pragma once
#include <string>
#include <glm/glm.hpp>
#include "render/draw2d.hpp"


// Kleines Immediate-Mode-GUI. Gehoert zur gamelib (Hilfs-Library fuer Spiele), NICHT zur Engine:
// es benutzt nur Draw2D zum Malen und bekommt die Maus als Zahlen.
//
// "Immediate Mode" heisst: es gibt keine Objekte, die du speicherst. Du rufst jeden Frame
// die Widgets auf, und sie malen sich selbst und sagen dir sofort, ob geklickt wurde:
//
//     gui.begin(mausX, mausY, mausLinksGedrueckt);
//     gui.panel("Titel", 20, 20, 260, 300);
//     if (gui.button("Los")) starte();
//     gui.checkbox("An", an);              // an = bool-Variable, wird direkt geaendert
//     gui.slider("Tempo", tempo, 0, 5);    // tempo = float-Variable
//
// Layout: panel() legt ein Fenster an, die Widgets danach stehen automatisch untereinander.
// WICHTIG: Die Widgets muessen jeden Frame in derselben Reihenfolge aufgerufen werden
// (so erkennt das GUI, welches gerade angeklickt ist).
class Gui{

    public:

        explicit Gui(Draw2D& d) : draw(d) {}

        // Einmal pro Frame, VOR allen Widgets.
        // mx, my = Mausposition in Pixeln, down = linke Maustaste gedrueckt
        void begin(float mx, float my, bool down);

        // Fenster mit Titel. Danach kommen die Widgets. h = Hoehe in Pixeln.
        void panel(const std::string& title, float x, float y, float w, float h);

        void label(const std::string& text);                    // Text
        bool button(const std::string& text);                   // true in dem Frame, in dem geklickt wird
        bool checkbox(const std::string& text, bool& value);    // true, wenn sich value geaendert hat
        bool slider(const std::string& text, float& value, float minV, float maxV);   // true, wenn value geaendert wurde
        void space(float pixels = 8.0f) { cy += pixels; }       // Abstand

        // true, wenn die Maus in diesem Frame ueber einem Panel ist.
        // Das Spiel kann damit z.B. "nicht schiessen" entscheiden. Gilt nach panel().
        bool mouseOver() const { return overGui; }

    private:

        // Liegt die Maus in diesem Rechteck?
        bool hit(float x, float y, float w, float h) const;

        // Style: Farben und Masse an EINER Stelle, damit man sie leicht aendert
        static constexpr float PAD = 12.0f;         // Abstand zum Panel-Rand
        static constexpr float ROW = 30.0f;         // Hoehe einer Zeile
        static constexpr float GAP = 8.0f;          // Abstand zwischen Zeilen
        static constexpr float TITLE = 34.0f;       // Hoehe der Titelleiste
        static constexpr float TEXT = 2.0f;         // Text-Vergroesserung

        //Private Variable
        Draw2D& draw;                               // hierhin wird gemalt (gehoert main)
        float mx = 0, my = 0;                       // Maus
        bool down = false;                          // Maustaste jetzt
        bool prevDown = false;                      // Maustaste im Frame davor (fuer "gerade geklickt")
        bool overGui = false;
        int idCounter = 0;                          // zaehlt die Widgets eines Frames
        int active = 0;                             // Widget, das gerade festgehalten wird (0 = keins)
        float px = 0, py = 0, pw = 0;               // aktuelles Panel
        float cy = 0;                               // naechste freie Zeile (y)

};
