#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include "net/bytes.hpp"

// ENet-Typen nur ankuendigen: so braucht niemand ausser net.cpp die ENet-Header.
struct _ENetHost;
struct _ENetPeer;


// Ein Ereignis aus dem Netzwerk. Wird von Net::poll() geliefert.
struct NetEvent{

    enum Type {
        None,               // (nichts)
        Connected,          // jemand hat sich verbunden (Server) bzw. unsere Verbindung steht (Client)
        Disconnected,       // Verbindung beendet oder verloren (auch: Verbindungsversuch fehlgeschlagen)
        Received            // ein Paket ist angekommen
    };

    Type type = None;
    int peer = -1;                  // von wem (Peer-ID, siehe Net)
    Uint8 channel = 0;              // auf welchem Kanal es kam (nur bei Received)
    std::vector<Uint8> data;        // der Inhalt (nur bei Received). Lesen mit ByteReader.
};


// Netzwerk ueber UDP mit der Library ENet. ENet liefert: Pakete zuverlaessig (kommen an, in Reihenfolge)
// oder unzuverlaessig (schnell, duerfen verloren gehen), mehrere Kanaele, Verbindungsaufbau, Ping, Timeout.
//
// EIN Net-Objekt ist entweder SERVER oder CLIENT:
//     Server:  net.startServer(7777);
//     Client:  net.startClient();  net.connect("192.168.0.5", 7777);
// Danach jeden Frame:
//     NetEvent ev;
//     while (net.poll(ev)) { switch (ev.type) { ... } }       // PFLICHT, sonst wird nichts gesendet/empfangen
//
// Peer-ID = Nummer einer Verbindung. Beim SERVER hat jeder Client eine (0 .. maxClients-1), sie wird
// nach dem Weggehen eines Clients spaeter fuer einen neuen wiederverwendet. Beim CLIENT ist der Server
// immer Peer 0 (Net::SERVER).
//
// Kein eigener Thread: alles passiert in poll(). Kein Verschluesseln, keine Anmeldung: Pakete von
// Fremden muessen vom Spiel geprueft werden (ByteReader::ok(), Werte auf Gueltigkeit pruefen).
// Kanaele: sind unabhaengig voneinander, ein verlorenes Paket auf Kanal 0 bremst Kanal 1 nicht.
class Net{

    public:

        static constexpr int SERVER = 0;                       // Peer-ID des Servers beim Client
        static constexpr size_t MAX_PACKET = 64 * 1024;        // groesstes erlaubtes Paket (Bytes), auch beim Empfangen

        Net() = default;
        ~Net() { stop(); }

        // Kopieren verboten (gehoert ein Netzwerk-Host)
        Net(const Net&) = delete;
        Net& operator=(const Net&) = delete;

        // Als Server auf einem UDP-Port lauschen. maxClients = wie viele gleichzeitig, channels = Anzahl Kanaele.
        // Gibt false zurueck (und schreibt ins Log), wenn es nicht klappt, z.B. Port schon belegt.
        bool startServer(Uint16 port, int maxClients = 32, int channels = 2);

        // Als Client starten (verbindet noch nicht)
        bool startClient(int channels = 2);

        // Client: Verbindung zu einem Server beginnen. host = IP ("192.168.0.5") oder Name ("localhost").
        // Gibt sofort zurueck: true = Versuch laeuft. Ob es klappt, sagt poll(): Connected oder Disconnected.
        // (Das Aufloesen eines Namens kann kurz warten, eine IP nicht.)
        // timeoutMs = so lange wird es mindestens versucht, bevor Disconnected kommt (ENet-Standard waeren 30 s, zu lang).
        // ENet verdoppelt die Wartezeit bei jedem Versuch und prueft nur nach ca. 0,5 / 1,5 / 3,5 / 7,5 / 15,5 s:
        // Disconnected kommt also beim ersten dieser Zeitpunkte, der nicht kleiner als timeoutMs ist
        // (Standard 7000 -> nach ca. 7,5 s). Nach dem Verbinden gelten wieder die normalen ENet-Timeouts.
        bool connect(const char* host, Uint16 port, Uint32 timeoutMs = 7000);

        // Alles beenden: alle Verbindungen freundlich trennen (wartet hoechstens 0,3 s), Host freigeben
        void stop();

        // Naechstes Ereignis holen. Gibt false zurueck, wenn gerade keins da ist.
        // Immer so benutzen:  while (net.poll(ev)) { ... }
        // Sendet dabei auch alles, was mit send()/broadcast() gesammelt wurde.
        bool poll(NetEvent& ev);

        // Paket an eine Verbindung schicken.
        //   reliable = true:  kommt sicher an und in der richtigen Reihenfolge (Chat, Anmeldung, Ereignisse)
        //   reliable = false: schnell, kann verloren gehen, alte Pakete werden uebersprungen (Positionen)
        // Gibt false zurueck, wenn es nicht ging (ungueltige/ nicht verbundene Peer-ID, Kanal falsch, zu gross).
        bool send(int peer, Uint8 channel, const void* data, size_t size, bool reliable = true);
        bool send(int peer, Uint8 channel, const ByteWriter& w, bool reliable = true) { return send(peer, channel, w.ptr(), w.size(), reliable); }

        // Dasselbe Paket an ALLE verbundenen Verbindungen (Server -> alle Clients)
        void broadcast(Uint8 channel, const void* data, size_t size, bool reliable = true);
        void broadcast(Uint8 channel, const ByteWriter& w, bool reliable = true) { broadcast(channel, w.ptr(), w.size(), reliable); }

        // Eine Verbindung freundlich beenden. Danach kommt ein Disconnected-Ereignis.
        void disconnect(int peer);

        // Gesammelte Pakete sofort senden (statt erst beim naechsten poll)
        void flush();

        bool isRunning() const { return host != nullptr; }
        bool isServer() const { return host != nullptr && server; }
        bool isClient() const { return host != nullptr && !server; }
        bool isConnected(int peer) const;               // ist diese Verbindung gerade aktiv?
        int connectedCount() const;                     // Anzahl aktiver Verbindungen
        int pingMs(int peer) const;                     // Umlaufzeit in ms (-1 = keine Verbindung). Direkt nach dem
                                                        // Verbinden steht dort ENets Startwert 500, bis gemessen wurde.
        std::string address(int peer) const;            // "192.168.0.7:51234" (leer = unbekannt)
        Uint32 bytesSent() const;                       // Summe gesendet seit start oder resetStats()
        Uint32 bytesReceived() const;
        void resetStats();

    private:

        _ENetPeer* peerOf(int id) const;                // ID -> ENet-Peer oder nullptr
        bool open(Uint16 port, int peers, int channels, bool asServer);

        //Private Variable
        _ENetHost* host = nullptr;                      // der ENet-Host (Socket + alle Verbindungen)
        bool server = false;                            // Rolle
        int channelCount = 0;                           // wie viele Kanaele wir angelegt haben

};
