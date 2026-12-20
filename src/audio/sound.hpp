#pragma once
#include <SDL3/SDL.h>


// Ein Klang im Arbeitsspeicher (fertig entpackt). Er wird nur geladen, nicht abgespielt:
// abgespielt wird er von Audio::play(). Ein Sound kann gleichzeitig beliebig oft laufen.
//
// Formate: .wav (alle gaengigen: 8/16/24/32 Bit, mono/stereo, jede Abtastrate)
//          .ogg (Vorbis)
// Die ganze Datei wird entpackt: fuer Musik von 3 Minuten sind das ca. 30 MB. Fuer ein Spiel in Ordnung.
//
// WICHTIG: Ein Sound darf nicht freigegeben werden, solange er noch laeuft.
// Audio::stop(...) / stopAll() davor, oder (einfacher) Sound VOR Audio anlegen, dann stirbt Audio zuerst.
class Sound{

    public:

        Sound() = default;
        ~Sound() { destroy(); }

        // Kopieren verboten (der Speicher wuerde doppelt freigegeben)
        Sound(const Sound&) = delete;
        Sound& operator=(const Sound&) = delete;

        // file = Pfad ab dem Ordner der .exe, z.B. "assets/beep.wav". Die Endung entscheidet (.wav / .ogg).
        // Gibt false zurueck und schreibt den Grund ins Log, wenn etwas nicht klappt.
        bool load(const char* file);

        void destroy();

        float duration() const;                         // Laenge in Sekunden (0 = nichts geladen)
        bool valid() const { return data != nullptr; }

        // Fuer Audio (Rohdaten und ihr Format)
        const SDL_AudioSpec& format() const { return spec; }
        const Uint8* bytes() const { return data; }
        Uint32 size() const { return length; }

    private:

        //Private Variable
        SDL_AudioSpec spec = {};        // Format: Abtastformat, Kanaele, Abtastrate (Samples pro Sekunde)
        Uint8* data = nullptr;          // die Samples (mit SDL_malloc angelegt, wird mit SDL_free freigegeben)
        Uint32 length = 0;              // Groesse in Bytes

};
