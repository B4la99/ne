#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <cstring>


// Baut ein Netzwerk-Paket Stueck fuer Stueck zusammen.
// Warum nicht einfach eine struct verschicken? Verschiedene Rechner/Compiler legen structs verschieden
// im Speicher ab (Ausrichtung, Byte-Reihenfolge). Hier wird jedes Feld einzeln und immer GLEICH geschrieben
// (kleinstes Byte zuerst = "little endian"), so verstehen sich alle Rechner.
//
//     ByteWriter w;  w.u8(2);  w.f32(x);  w.f32(y);  net.send(peer, 1, w, false);
class ByteWriter{

    public:

        void u8(Uint8 v)   { buf.push_back(v); }
        void u16(Uint16 v) { u8((Uint8)(v & 0xFF)); u8((Uint8)(v >> 8)); }
        void u32(Uint32 v) { u16((Uint16)(v & 0xFFFF)); u16((Uint16)(v >> 16)); }
        void i32(Sint32 v) { u32((Uint32)v); }
        void f32(float v)  { Uint32 bits; std::memcpy(&bits, &v, 4); u32(bits); }      // float als seine 32 Bits

        // Text: erst die Laenge (u16, max 65535 Zeichen), dann die Zeichen
        void str(const std::string& s){
            size_t n = s.size() > 65535 ? 65535 : s.size();
            u16((Uint16)n);
            buf.insert(buf.end(), s.begin(), s.begin() + (long)n);
        }

        // Rohe Bytes anhaengen
        void bytes(const void* p, size_t n){
            const Uint8* b = (const Uint8*)p;
            buf.insert(buf.end(), b, b + n);
        }

        void clear() { buf.clear(); }
        size_t size() const { return buf.size(); }
        const Uint8* ptr() const { return buf.data(); }
        const std::vector<Uint8>& data() const { return buf; }

    private:

        //Private Variable
        std::vector<Uint8> buf;         // der bisherige Inhalt

};


// Liest ein Paket in derselben Reihenfolge, in der es geschrieben wurde.
// SICHER: Wer ueber das Ende hinaus liest, bekommt 0 und ok() wird false. Ein kaputtes oder boeses Paket
// kann also nie ausserhalb des Speichers lesen. Nach dem Lesen IMMER ok() pruefen, bevor man den Werten traut.
//
//     ByteReader r(ev.data);  Uint8 type = r.u8();  float x = r.f32();  float y = r.f32();
//     if (!r.ok()) return;                    // Paket war zu kurz -> wegwerfen
class ByteReader{

    public:

        ByteReader(const Uint8* data, size_t size) : p(data), n(size) {}
        explicit ByteReader(const std::vector<Uint8>& v) : p(v.data()), n(v.size()) {}

        Uint8 u8(){
            if(!need(1)) return 0;
            return p[pos++];
        }
        Uint16 u16(){
            if(!need(2)) return 0;
            Uint16 v = (Uint16)(p[pos] | (p[pos + 1] << 8));
            pos += 2;
            return v;
        }
        Uint32 u32(){
            if(!need(4)) return 0;
            Uint32 v = (Uint32)p[pos] | ((Uint32)p[pos + 1] << 8) | ((Uint32)p[pos + 2] << 16) | ((Uint32)p[pos + 3] << 24);
            pos += 4;
            return v;
        }
        Sint32 i32() { return (Sint32)u32(); }
        float f32(){
            Uint32 bits = u32();
            float v;
            std::memcpy(&v, &bits, 4);
            return v;
        }
        std::string str(){
            Uint16 len = u16();
            if(!need(len)) return std::string();           // Laenge passt nicht ins Paket
            std::string s((const char*)p + pos, len);
            pos += len;
            return s;
        }

        bool ok() const { return good; }                    // false = es wurde ueber das Ende gelesen
        size_t left() const { return n - pos; }             // so viele Bytes sind noch uebrig

    private:

        // Sind noch mindestens count Bytes da? Wenn nicht: Fehler merken
        bool need(size_t count){
            if(!good || count > n - pos){
                good = false;
                return false;
            }
            return true;
        }

        //Private Variable
        const Uint8* p;                 // Daten (gehoeren dem Aufrufer, muessen so lange leben wie der Reader)
        size_t n;                       // Groesse
        size_t pos = 0;                 // Leseposition
        bool good = true;

};
