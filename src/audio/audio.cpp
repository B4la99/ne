#include "audio/audio.hpp"
#include <algorithm>


bool Audio::start(){

    if(device) return true;             // schon gestartet

    // Audio ist ein eigener Teil von SDL. Das Fenster hat nur Video gestartet.
    if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){
        SDL_Log("Audio: %s", SDL_GetError());
        return false;
    }
    audioInitialized = true;

    // Standard-Ausgabegeraet oeffnen. Wir wuenschen 48000 Hz Stereo, Fliesskomma (genau genug zum Mischen).
    // SDL nimmt, was das Geraet kann, und rechnet um.
    SDL_AudioSpec want = {};
    want.format = SDL_AUDIO_F32;
    want.channels = 2;
    want.freq = 48000;
    device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want);
    if(!device){
        SDL_Log("Audio Geraet: %s", SDL_GetError());
        shutdown();
        return false;
    }

    int frames = 0;
    SDL_GetAudioDeviceFormat(device, &deviceSpec, &frames);     // das Format, das wirklich benutzt wird
    SDL_ResumeAudioDevice(device);                              // sicherheitshalber: nicht pausiert
    SDL_SetAudioDeviceGain(device, master);
    return true;
}


void Audio::shutdown(){
    stopAll();
    if(device) SDL_CloseAudioDevice(device);
    device = 0;
    if(audioInitialized) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    audioInitialized = false;
}


// Lautstaerke der Stimme = eigene * Gruppe. (Master gilt fuers ganze Geraet.)
void Audio::applyGain(const Voice& v){
    SDL_SetAudioStreamGain(v.stream, v.volume * groupVol[v.group]);
}


void Audio::destroyVoice(Voice& v){
    // DestroyAudioStream loest den Stream vom Geraet und gibt ihn frei
    if(v.stream) SDL_DestroyAudioStream(v.stream);
    v.stream = nullptr;
}


// Schleife: so viel von vorn nachlegen, dass immer LOOP_AHEAD Sekunden bereitliegen.
// So bleibt der Ton auch dann lueckenlos, wenn das Spiel kurz haengt (z.B. Fenster wird verschoben).
void Audio::fillLoop(Voice& v){
    const SDL_AudioSpec& f = v.sound->format();
    int target = (int)(LOOP_AHEAD * (float)f.freq * (float)SDL_AUDIO_FRAMESIZE(f));
    // Obergrenze, falls etwas schiefgeht: nie in einer Endlosschleife haengen bleiben
    for(int guard = 0; guard < 1000 && SDL_GetAudioStreamQueued(v.stream) < target; guard++)
        if(!SDL_PutAudioStreamData(v.stream, v.sound->bytes(), (int)v.sound->size())) break;
}


int Audio::addVoice(const Sound& sound, float volume, float pitch, bool loop, Group group){

    if(!device) return 0;
    if(!sound.valid()){
        SDL_Log("Audio: leerer Sound kann nicht abgespielt werden");
        return 0;
    }
    if(voices.size() >= MAX_VOICES){
        if(!warnedFull) SDL_Log("Audio: mehr als %zu Stimmen gleichzeitig, neue Sounds werden ignoriert", MAX_VOICES);
        warnedFull = true;
        return 0;
    }
    if(sound.size() > 0x7FFFFFFF) return 0;     // SDL_PutAudioStreamData nimmt int

    // Stream: nimmt Daten im Format des Sounds an und gibt sie im Format des Geraets ab (rechnet um)
    SDL_AudioStream* stream = SDL_CreateAudioStream(&sound.format(), &deviceSpec);
    if(!stream){
        SDL_Log("Audio Stream: %s", SDL_GetError());
        return 0;
    }
    // Ab hier holt das Geraet seine Daten aus dem Stream und mischt alle gebundenen Streams zusammen
    if(!SDL_BindAudioStream(device, stream)){
        SDL_Log("Audio Bind: %s", SDL_GetError());
        SDL_DestroyAudioStream(stream);
        return 0;
    }

    Voice v = {nextId++, stream, &sound, loop, std::max(0.0f, volume), group};
    applyGain(v);
    SDL_SetAudioStreamFrequencyRatio(stream, std::clamp(pitch, 0.01f, 100.0f));

    if(loop){
        fillLoop(v);
    }else{
        SDL_PutAudioStreamData(stream, sound.bytes(), (int)sound.size());
        SDL_FlushAudioStream(stream);           // "Ende der Daten": auch der letzte Rest wird umgerechnet
    }

    voices.push_back(v);
    return v.id;
}


int Audio::play(const Sound& sound, float volume, float pitch, bool loop){
    return addVoice(sound, volume, pitch, loop, SFX);
}


int Audio::playMusic(const Sound& sound, float volume){
    stopMusic();                                // alte Musik ersetzen
    musicId = addVoice(sound, volume, 1.0f, true, MUSIC);
    return musicId;
}


Audio::Voice* Audio::find(int id){
    for(Voice& v : voices) if(v.id == id) return &v;
    return nullptr;
}


const Audio::Voice* Audio::find(int id) const{
    for(const Voice& v : voices) if(v.id == id) return &v;
    return nullptr;
}


bool Audio::isPlaying(int id) const{
    return id != 0 && find(id) != nullptr;
}


void Audio::stop(int id){
    for(size_t i = 0; i < voices.size(); i++){
        if(voices[i].id != id) continue;
        destroyVoice(voices[i]);
        voices.erase(voices.begin() + (long)i);
        if(id == musicId) musicId = 0;
        return;
    }
}


void Audio::stopMusic(){
    if(musicId) stop(musicId);
    musicId = 0;
}


void Audio::stopAll(){
    for(Voice& v : voices) destroyVoice(v);
    voices.clear();
    musicId = 0;
}


void Audio::setVolume(int id, float volume){
    if(Voice* v = find(id)){
        v->volume = std::max(0.0f, volume);
        applyGain(*v);
    }
}


void Audio::setPitch(int id, float pitch){
    if(Voice* v = find(id)) SDL_SetAudioStreamFrequencyRatio(v->stream, std::clamp(pitch, 0.01f, 100.0f));
}


void Audio::setMasterVolume(float v){
    master = std::max(0.0f, v);
    if(device) SDL_SetAudioDeviceGain(device, master);
}


void Audio::setSfxVolume(float v){
    groupVol[SFX] = std::max(0.0f, v);
    for(const Voice& x : voices) if(x.group == SFX) applyGain(x);
}


void Audio::setMusicVolume(float v){
    groupVol[MUSIC] = std::max(0.0f, v);
    for(const Voice& x : voices) if(x.group == MUSIC) applyGain(x);
}


void Audio::update(){

    if(!device) return;

    for(size_t i = 0; i < voices.size();){
        Voice& v = voices[i];

        if(v.loop){
            fillLoop(v);                // Schleife nie leer werden lassen
            i++;
            continue;
        }

        // Effekt fertig: nichts mehr in der Warteschlange (Queued) und nichts mehr umgerechnet bereit (Available)
        if(SDL_GetAudioStreamQueued(v.stream) == 0 && SDL_GetAudioStreamAvailable(v.stream) == 0){
            if(v.id == musicId) musicId = 0;
            destroyVoice(v);
            voices.erase(voices.begin() + (long)i);
        }else{
            i++;
        }
    }
}
