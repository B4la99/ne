#include "net/net.hpp"
#include <enet/enet.h>
#include <cstdio>


// enet_initialize / enet_deinitialize gehoeren zusammen und gelten fuers ganze Programm.
// Mehrere Net-Objekte (z.B. Server und Client im selben Programm) teilen sich das: wir zaehlen mit.
static int g_enetUsers = 0;

static bool enetAcquire(){
    if(g_enetUsers == 0 && enet_initialize() != 0){
        SDL_Log("Net: enet_initialize fehlgeschlagen");
        return false;
    }
    g_enetUsers++;
    return true;
}

static void enetRelease(){
    if(g_enetUsers > 0 && --g_enetUsers == 0) enet_deinitialize();
}


bool Net::open(Uint16 port, int peers, int channels, bool asServer){

    if(host){
        SDL_Log("Net: laeuft schon (erst stop())");
        return false;
    }
    if(peers < 1 || channels < 1 || channels > 255){
        SDL_Log("Net: ungueltige Zahl Clients (%d) oder Kanaele (%d)", peers, channels);
        return false;
    }
    if(!enetAcquire()) return false;

    if(asServer){
        ENetAddress addr;
        addr.host = ENET_HOST_ANY;                  // auf allen Netzwerkkarten lauschen
        addr.port = port;
        host = enet_host_create(&addr, (size_t)peers, (size_t)channels, 0, 0);          // 0 = Bandbreite unbegrenzt
    }else{
        host = enet_host_create(nullptr, (size_t)peers, (size_t)channels, 0, 0);        // Client: keine feste Adresse
    }
    if(!host){
        SDL_Log("Net: Host konnte nicht erstellt werden%s", asServer ? " (Port schon belegt?)" : "");
        enetRelease();
        return false;
    }

    // Schutz gegen riesige Pakete von Fremden: ENet verwirft alles, was groesser ist
    host->maximumPacketSize = MAX_PACKET;
    host->maximumWaitingData = 1024 * 1024;

    server = asServer;
    channelCount = channels;
    return true;
}


bool Net::startServer(Uint16 port, int maxClients, int channels){
    return open(port, maxClients, channels, true);
}


bool Net::startClient(int channels){
    return open(0, 1, channels, false);             // ein Client hat genau eine Verbindung: zum Server
}


bool Net::connect(const char* hostName, Uint16 port, Uint32 timeoutMs){

    if(!host || server){
        SDL_Log("Net: connect() gibt es nur beim Client (erst startClient())");
        return false;
    }

    ENetAddress addr;
    if(enet_address_set_host(&addr, hostName) != 0){
        SDL_Log("Net: Adresse '%s' nicht gefunden", hostName);
        return false;
    }
    addr.port = port;

    ENetPeer* peer = enet_host_connect(host, &addr, (size_t)channelCount, 0);
    if(!peer){
        SDL_Log("Net: Verbindung konnte nicht gestartet werden (laeuft schon eine?)");
        return false;
    }

    // Verbindungsversuch nach timeoutMs aufgeben (Parameter: Limit, Minimum, Maximum; 0 = ENet-Standard)
    if(timeoutMs < 1000) timeoutMs = 1000;
    enet_peer_timeout(peer, 0, timeoutMs < 5000 ? timeoutMs : 5000, timeoutMs);
    return true;
}


void Net::stop(){

    if(!host) return;

    // Alle freundlich trennen und kurz warten, damit die Gegenseite "Disconnected" bekommt
    bool any = false;
    for(size_t i = 0; i < host->peerCount; i++){
        ENetPeer* p = &host->peers[i];
        if(p->state == ENET_PEER_STATE_CONNECTED){
            enet_peer_disconnect(p, 0);
            any = true;
        }
    }
    if(any){
        ENetEvent e;
        for(Uint64 t0 = SDL_GetTicks(); SDL_GetTicks() - t0 < 300;){
            while(enet_host_service(host, &e, 10) > 0)
                if(e.type == ENET_EVENT_TYPE_RECEIVE) enet_packet_destroy(e.packet);   // Rest wegwerfen
            bool open = false;
            for(size_t i = 0; i < host->peerCount; i++)
                if(host->peers[i].state != ENET_PEER_STATE_DISCONNECTED) open = true;
            if(!open) break;
        }
    }

    enet_host_destroy(host);
    host = nullptr;
    server = false;
    channelCount = 0;
    enetRelease();
}


bool Net::poll(NetEvent& ev){

    ev = NetEvent();                                // aufraeumen
    if(!host) return false;

    ENetEvent e;
    // 0 = nicht warten. Verarbeitet eingehende UND ausgehende Pakete.
    if(enet_host_service(host, &e, 0) <= 0) return false;

    ev.peer = e.peer ? (int)e.peer->incomingPeerID : -1;     // Nummer = Platz im Peer-Array

    switch(e.type){
        case ENET_EVENT_TYPE_CONNECT:
            ev.type = NetEvent::Connected;
            // Verbindung steht: wieder die normalen Timeouts (der kurze war nur fuer den Verbindungsaufbau)
            if(!server && e.peer) enet_peer_timeout(e.peer, 0, 0, 0);
            break;
        case ENET_EVENT_TYPE_DISCONNECT:
            ev.type = NetEvent::Disconnected;
            break;
        case ENET_EVENT_TYPE_RECEIVE:
            ev.type = NetEvent::Received;
            ev.channel = e.channelID;
            ev.data.assign(e.packet->data, e.packet->data + e.packet->dataLength);   // kopieren
            enet_packet_destroy(e.packet);                                            // ENet-Speicher freigeben
            break;
        default:
            ev.type = NetEvent::None;
            break;
    }
    return true;
}


ENetPeer* Net::peerOf(int id) const{
    if(!host || id < 0 || (size_t)id >= host->peerCount) return nullptr;
    return &host->peers[id];
}


bool Net::send(int peerId, Uint8 channel, const void* data, size_t size, bool reliable){

    ENetPeer* peer = peerOf(peerId);
    if(!peer || peer->state != ENET_PEER_STATE_CONNECTED) return false;
    if(channel >= channelCount || size > MAX_PACKET || (!data && size > 0)) return false;

    // flags: RELIABLE = sicher und in Reihenfolge. 0 = unzuverlaessig (aber nie doppelt, nie in falscher Reihenfolge)
    ENetPacket* pkt = enet_packet_create(data, size, reliable ? ENET_PACKET_FLAG_RELIABLE : 0);
    if(!pkt) return false;
    if(enet_peer_send(peer, channel, pkt) < 0){
        enet_packet_destroy(pkt);                  // ging nicht: Paket gehoert noch uns
        return false;
    }
    return true;                                   // ab hier gehoert das Paket ENet
}


void Net::broadcast(Uint8 channel, const void* data, size_t size, bool reliable){

    if(!host || channel >= channelCount || size > MAX_PACKET || (!data && size > 0)) return;

    ENetPacket* pkt = enet_packet_create(data, size, reliable ? ENET_PACKET_FLAG_RELIABLE : 0);
    if(!pkt) return;
    enet_host_broadcast(host, channel, pkt);       // schickt an alle verbundenen. ENet gibt das Paket spaeter frei
}


void Net::disconnect(int peerId){
    ENetPeer* peer = peerOf(peerId);
    if(peer && peer->state == ENET_PEER_STATE_CONNECTED) enet_peer_disconnect(peer, 0);
}


void Net::flush(){
    if(host) enet_host_flush(host);
}


bool Net::isConnected(int peerId) const{
    ENetPeer* peer = peerOf(peerId);
    return peer && peer->state == ENET_PEER_STATE_CONNECTED;
}


int Net::connectedCount() const{
    if(!host) return 0;
    int n = 0;
    for(size_t i = 0; i < host->peerCount; i++)
        if(host->peers[i].state == ENET_PEER_STATE_CONNECTED) n++;
    return n;
}


int Net::pingMs(int peerId) const{
    ENetPeer* peer = peerOf(peerId);
    if(!peer || peer->state != ENET_PEER_STATE_CONNECTED) return -1;
    return (int)peer->roundTripTime;
}


std::string Net::address(int peerId) const{
    ENetPeer* peer = peerOf(peerId);
    if(!peer || peer->state != ENET_PEER_STATE_CONNECTED) return std::string();
    char ip[64] = {0};
    if(enet_address_get_host_ip(&peer->address, ip, sizeof(ip)) != 0) return std::string();
    return std::string(ip) + ":" + std::to_string(peer->address.port);
}


Uint32 Net::bytesSent() const { return host ? host->totalSentData : 0; }
Uint32 Net::bytesReceived() const { return host ? host->totalReceivedData : 0; }


void Net::resetStats(){
    if(!host) return;
    host->totalSentData = 0;
    host->totalReceivedData = 0;
}
