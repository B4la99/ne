#include "audio/sound.hpp"
#include <string>
#include <cstdlib>      // free (stb_vorbis legt den Speicher mit malloc an)
#include <climits>

// stb_vorbis (siehe vorbis_impl.c). extern "C", weil die Datei als C uebersetzt wird.
// Rueckgabe: Anzahl Samples PRO KANAL, oder -1 bei einem Fehler. output = mit malloc angelegt.
extern "C" int stb_vorbis_decode_memory(const unsigned char* mem, int len,
                                        int* channels, int* sample_rate, short** output);


// Endung pruefen (Gross/Klein egal)
static bool hasExt(const std::string& path, const char* ext){
    size_t n = SDL_strlen(ext);
    if(path.size() < n) return false;
    return SDL_strcasecmp(path.c_str() + path.size() - n, ext) == 0;
}


bool Sound::load(const char* file){

    if(data) destroy();         // erneutes load() ersetzt den alten Inhalt

    std::string path = std::string(SDL_GetBasePath()) + file;

    if(hasExt(path, ".wav")){
        // SDL liest die WAV-Datei und sagt uns das Format. data kommt von SDL und wird mit SDL_free freigegeben.
        if(!SDL_LoadWAV(path.c_str(), &spec, &data, &length)){
            SDL_Log("Sound '%s': %s", path.c_str(), SDL_GetError());
            data = nullptr;
            length = 0;
            return false;
        }
        return true;
    }

    if(hasExt(path, ".ogg")){
        // 1. Datei komplett lesen
        size_t fileSize = 0;
        void* fileData = SDL_LoadFile(path.c_str(), &fileSize);
        if(!fileData){
            SDL_Log("Sound '%s': %s", path.c_str(), SDL_GetError());
            return false;
        }
        if(fileSize > INT_MAX){
            SDL_Log("Sound '%s': Datei zu gross", path.c_str());
            SDL_free(fileData);
            return false;
        }

        // 2. Entpacken. Ergebnis: 16-Bit-Samples, bei Stereo abwechselnd links, rechts, links, ...
        int channels = 0, rate = 0;
        short* pcm = nullptr;
        int frames = stb_vorbis_decode_memory((const unsigned char*)fileData, (int)fileSize, &channels, &rate, &pcm);
        SDL_free(fileData);
        if(frames <= 0 || !pcm || channels < 1){
            SDL_Log("Sound '%s': kein gueltiges OGG Vorbis", path.c_str());
            if(pcm) free(pcm);
            return false;
        }

        // 3. In einen SDL-Speicher kopieren, damit alle Sounds gleich freigegeben werden (SDL_free)
        Uint64 bytes = (Uint64)frames * (Uint64)channels * sizeof(short);
        if(bytes > 0xFFFFFFFFu){
            SDL_Log("Sound '%s': zu gross", path.c_str());
            free(pcm);
            return false;
        }
        data = (Uint8*)SDL_malloc((size_t)bytes);
        if(!data){
            free(pcm);
            return false;
        }
        SDL_memcpy(data, pcm, (size_t)bytes);
        free(pcm);

        spec.format = SDL_AUDIO_S16;            // stb_vorbis liefert short (16 Bit, native Byte-Reihenfolge)
        spec.channels = channels;
        spec.freq = rate;
        length = (Uint32)bytes;
        return true;
    }

    SDL_Log("Sound '%s': nur .wav und .ogg werden unterstuetzt", path.c_str());
    return false;
}


void Sound::destroy(){
    if(data) SDL_free(data);
    data = nullptr;
    length = 0;
    spec = {};
}


float Sound::duration() const{
    if(!data || spec.freq <= 0) return 0.0f;
    // Bytes / (Bytes pro Sample-Frame * Frames pro Sekunde)
    return (float)length / (float)(SDL_AUDIO_FRAMESIZE(spec) * spec.freq);
}
