#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "audio/sound.hpp"


// Spielt Sounds ab: mischt beliebig viele gleichzeitig ("Stimmen" = voices) auf ein Audio-Geraet.
//
// Benutzung:
//     Sound beep;  beep.load("assets/beep.wav");      // Sound VOR Audio anlegen
//     Audio audio; audio.start();
//     ...jeden Frame:  audio.update();                // PFLICHT, sonst laufen Schleifen irgendwann leer
//     int id = audio.play(beep);                      // einmal abspielen (Effekt)
//     audio.playMusic(song);                          // Musik: Endlosschleife, immer nur eine
//
// Es gibt drei Lautstaerken, sie werden multipliziert:
//     Lautstaerke des Sounds (play-Parameter)  *  Gruppe (Effekte oder Musik)  *  Master (alles)
// Alle Lautstaerken: 0 = stumm, 1 = unveraendert, >1 = lauter (kann uebersteuern).
//
// Fehlt ein Audio-Geraet (z.B. Server ohne Soundkarte), liefert start() false. Danach tun alle
// Funktionen nichts und play() gibt 0 zurueck: das Spiel kann ohne Ton weiterlaufen.
// WICHTIG: Audio muss vor Window sterben (SDL_Quit) -> in main NACH Window anlegen.
class Audio{

    public:

        // Zu welcher Gruppe eine Stimme gehoert (jede Gruppe hat eine eigene Lautstaerke)
        enum Group { SFX = 0, MUSIC = 1 };

        Audio() = default;
        ~Audio() { shutdown(); }

        // Kopieren verboten (Geraet und Streams gehoeren uns)
        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;

        // Einmal am Anfang: Audio-System starten, Standard-Ausgabegeraet oeffnen
        bool start();
        void shutdown();

        // Jeden Frame: fertige Stimmen aufraeumen, Schleifen nachfuellen
        void update();

        // Effekt abspielen. volume 0..1, pitch = Tonhoehe/Tempo (1 = normal, 2 = doppelt so schnell und eine
        // Oktave hoeher, 0.5 = halb so schnell und tiefer), loop = Endlosschleife.
        // Gibt eine ID zurueck (zum Stoppen / Aendern), oder 0, wenn es nicht ging (kein Geraet, zu viele Stimmen).
        int play(const Sound& sound, float volume = 1.0f, float pitch = 1.0f, bool loop = false);

        // Musik abspielen (Gruppe MUSIC, Endlosschleife). Laeuft schon Musik, wird sie ersetzt.
        int playMusic(const Sound& sound, float volume = 1.0f);

        void stop(int id);                          // eine Stimme beenden (unbekannte ID: nichts passiert)
        void stopMusic();
        void stopAll();                             // alle Stimmen, auch Musik
        bool isPlaying(int id) const;               // laeuft diese Stimme noch?
        bool isMusicPlaying() const { return isPlaying(musicId); }
        void setVolume(int id, float volume);       // Lautstaerke einer laufenden Stimme
        void setPitch(int id, float pitch);         // Tonhoehe einer laufenden Stimme (0.01 .. 100)

        void setMasterVolume(float v);              // alles
        void setSfxVolume(float v);                 // alle Effekte
        void setMusicVolume(float v);               // Musik
        float masterVolume() const { return master; }
        float sfxVolume() const { return groupVol[SFX]; }
        float musicVolume() const { return groupVol[MUSIC]; }

        int activeVoices() const { return (int)voices.size(); }
        bool isRunning() const { return device != 0; }

    private:

        // Eine laufende Stimme
        struct Voice{
            int id;                         // eindeutige Nummer (nie 0, nie doppelt)
            SDL_AudioStream* stream;        // Umrechner + Warteschlange, ans Geraet gebunden
            const Sound* sound;             // woher die Daten kommen (gehoert main)
            bool loop;                      // Endlosschleife?
            float volume;                   // eigene Lautstaerke
            Group group;                    // Effekt oder Musik
        };

        int addVoice(const Sound& sound, float volume, float pitch, bool loop, Group group);
        Voice* find(int id);
        const Voice* find(int id) const;
        void applyGain(const Voice& v);             // volume * Gruppe -> Stream
        void fillLoop(Voice& v);                    // Schleife nachfuellen
        void destroyVoice(Voice& v);

        static constexpr size_t MAX_VOICES = 32;    // mehr gleichzeitig gibt es nicht
        static constexpr float LOOP_AHEAD = 3.0f;   // Schleifen halten so viele Sekunden im Voraus bereit

        //Private Variable
        SDL_AudioDeviceID device = 0;               // das geoeffnete Ausgabegeraet (0 = keins)
        SDL_AudioSpec deviceSpec = {};              // dessen Format (alle Streams werden hierhin umgerechnet)
        bool audioInitialized = false;              // haben wir SDL_INIT_AUDIO gestartet?
        std::vector<Voice> voices;
        int nextId = 1;
        int musicId = 0;                            // ID der laufenden Musik (0 = keine)
        float master = 1.0f;
        float groupVol[2] = {1.0f, 1.0f};           // Lautstaerke je Gruppe (SFX, MUSIC)
        bool warnedFull = false;                    // "zu viele Stimmen" nur einmal melden

};
