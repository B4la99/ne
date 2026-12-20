// netdemo: Server und Clients, die ihre Quadrate synchronisieren.
//
//   Server starten:   netdemo.exe server [port]
//   Client starten:   netdemo.exe client [host] [port] [auto]      (host z.B. 127.0.0.1)
//
// Client: WASD bewegt das eigene Quadrat (die Tasten stehen hier im Example, nicht in der Engine).
// "auto" laesst das Quadrat von selbst im Kreis laufen (zum Testen ohne Tastatur).
//
// Protokoll (alles mit ByteWriter/ByteReader, Kanal 0 = zuverlaessig, Kanal 1 = schnell):
//   Server -> Client  WELCOME  (Kanal 0, zuverlaessig)   u8 typ, u8 deine ID
//   Client -> Server  POS      (Kanal 1, unzuverlaessig) u8 typ, f32 x, f32 y     (30 mal pro Sekunde)
//   Server -> alle    STATE    (Kanal 1, unzuverlaessig) u8 typ, u8 anzahl, dann je Spieler: u8 id, f32 x, f32 y   (20 mal pro Sekunde)
#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "render/gpu.hpp"
#include "render/draw2d.hpp"
#include "net/net.hpp"
#include "gamelib/gui.hpp"
#include <map>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstring>

enum MsgType : Uint8 { MSG_WELCOME = 1, MSG_POS = 2, MSG_STATE = 3 };

static const float ARENA_W = 780.0f, ARENA_H = 580.0f;     // Spielfeld in "Spielfeld-Pixeln"
static const float ARENA_X = 300.0f, ARENA_Y = 20.0f;      // wo es im Fenster liegt
static const float SQUARE = 30.0f;

// Ein Spieler: Position, wie sie gerade gezeichnet wird (shownX/Y), und wohin sie laut Netz soll (x/y)
struct Player {
    float x = 0, y = 0;
    float shownX = 0, shownY = 0;
};

static glm::vec4 colorOf(int id) {
    // einfache, gut unterscheidbare Farben nach ID
    static const float c[8][3] = {{1,0.35f,0.35f},{0.35f,0.9f,0.4f},{0.4f,0.6f,1},{1,0.85f,0.3f},{0.8f,0.4f,1},{0.3f,0.9f,0.9f},{1,0.6f,0.2f},{0.9f,0.9f,0.9f}};
    return glm::vec4(c[id % 8][0], c[id % 8][1], c[id % 8][2], 1.0f);
}

static bool finite(float v) { return std::isfinite(v); }

int main(int argc, char* argv[]) {

    // ---- Kommandozeile ----
    bool isServer = (argc > 1 && std::strcmp(argv[1], "server") == 0);
    bool isClient = (argc > 1 && std::strcmp(argv[1], "client") == 0);
    if (!isServer && !isClient) {
        SDL_Log("Aufruf: netdemo server [port]   oder   netdemo client [host] [port] [auto]");
        return 1;
    }
    std::string host = "127.0.0.1";
    int port = 7777;
    bool autoMove = false;
    for (int i = 2; i < argc; i++) {
        std::string a = argv[i];
        if (a == "auto") autoMove = true;
        else if (isClient && i == 2) host = a;
        else port = std::atoi(a.c_str());
    }
    if (isServer && argc > 2) port = std::atoi(argv[2]);
    if (port < 1 || port > 65535) { SDL_Log("Port ungueltig"); return 1; }

    // ---- Fenster, GPU, 2D, GUI (Reihenfolge wichtig, siehe befehle.md) ----
    Window window;
    window.setAll(isServer ? "net server" : "net client", 1100, 620, 0);
    if (!window.init()) return 1;
    Gpu gpu;
    if (!gpu.start(window.handle())) return 1;
    Draw2D ui;
    if (!ui.create(gpu)) return 1;
    Gui gui(ui);

    // ---- Netzwerk ----
    Net net;
    if (isServer) {
        if (!net.startServer((Uint16)port, 16, 2)) return 1;
    } else {
        if (!net.startClient(2)) return 1;
        if (!net.connect(host.c_str(), (Uint16)port)) return 1;
    }

    std::map<int, Player> players;       // Server: alle Verbundenen. Client: alle laut letztem STATE (+ ich selbst)
    int myId = -1;                       // nur Client: meine ID (kommt mit WELCOME)
    bool connected = false;              // nur Client: steht die Verbindung?
    std::string status = isServer ? "wartet auf Clients" : "verbinde ...";
    float sendTimer = 0, stateTimer = 0, time = 0, statTimer = 0;
    Uint32 lastSent = 0, lastRecv = 0;
    int sentPerSec = 0, recvPerSec = 0;
    bool quit = false;

    Mainloop loop;
    loop.run([&](float dt, const Input& input) {
        if (quit || input.pressed(SDL_SCANCODE_ESCAPE)) return false;
        time += dt;

        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
        if (w == 0 || h == 0) return true;

        // ---------- Netzwerk: alle Ereignisse abholen (jeden Frame!) ----------
        NetEvent ev;
        while (net.poll(ev)) {
            if (ev.type == NetEvent::Connected) {
                if (isServer) {
                    // Neuer Client: Spieler anlegen und ihm seine ID sagen (zuverlaessig!)
                    players[ev.peer] = Player{ARENA_W / 2, ARENA_H / 2, ARENA_W / 2, ARENA_H / 2};
                    ByteWriter wr;
                    wr.u8(MSG_WELCOME);
                    wr.u8((Uint8)ev.peer);
                    net.send(ev.peer, 0, wr, true);
                    status = "Client " + std::to_string(ev.peer) + " verbunden";
                    SDL_Log("Client %d verbunden von %s", ev.peer, net.address(ev.peer).c_str());   // Adresse ins Log (passt nicht ins Panel)
                } else {
                    connected = true;
                    status = "verbunden";
                }
            } else if (ev.type == NetEvent::Disconnected) {
                if (isServer) {
                    players.erase(ev.peer);
                    status = "Client " + std::to_string(ev.peer) + " weg";
                } else {
                    connected = false;
                    myId = -1;
                    players.clear();
                    status = "Verbindung weg oder fehlgeschlagen";
                }
            } else if (ev.type == NetEvent::Received) {
                ByteReader r(ev.data);
                Uint8 type = r.u8();
                if (!isServer && type == MSG_WELCOME) {
                    Uint8 id = r.u8();
                    if (r.ok()) myId = id;
                } else if (isServer && type == MSG_POS) {
                    float x = r.f32(), y = r.f32();
                    // Pakete von aussen NIE blind vertrauen: lang genug? Zahl gueltig? im Spielfeld?
                    auto it = players.find(ev.peer);
                    if (r.ok() && finite(x) && finite(y) && it != players.end()) {
                        it->second.x = std::fmin(std::fmax(x, 0.0f), ARENA_W - SQUARE);
                        it->second.y = std::fmin(std::fmax(y, 0.0f), ARENA_H - SQUARE);
                    }
                } else if (!isServer && type == MSG_STATE) {
                    Uint8 count = r.u8();
                    std::map<int, Player> next;
                    for (int i = 0; i < count && r.ok(); i++) {
                        int id = r.u8();
                        float x = r.f32(), y = r.f32();
                        if (!r.ok() || !finite(x) || !finite(y)) break;
                        Player p = players.count(id) ? players[id] : Player{x, y, x, y};   // neu: kein Gleiten von (0,0)
                        if (id != myId) { p.x = x; p.y = y; }       // fremde: Zielposition. Eigene bestimmen wir selbst.
                        next[id] = p;
                    }
                    if (r.ok()) {
                        // Wer im STATE fehlt, ist weg. Mich selbst behalte ich lokal.
                        if (myId >= 0 && players.count(myId) && !next.count(myId)) next[myId] = players[myId];
                        players = next;
                    }
                }
            }
        }

        // ---------- Client: eigenes Quadrat bewegen und Position schicken ----------
        if (isClient && connected && myId >= 0) {
            Player& me = players[myId];
            if (me.x == 0 && me.y == 0 && me.shownX == 0) me = Player{ARENA_W / 2, ARENA_H / 2, ARENA_W / 2, ARENA_H / 2};
            float speed = 260.0f;
            if (autoMove) {
                // im Kreis, jeder Client mit eigener Phase (ID)
                me.x = ARENA_W / 2 + 200.0f * std::cos(time * 1.2f + myId * 1.7f) - SQUARE / 2;
                me.y = ARENA_H / 2 + 150.0f * std::sin(time * 1.2f + myId * 1.7f) - SQUARE / 2;
            } else {
                me.x += ((input.down(SDL_SCANCODE_D) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_A) ? 1.0f : 0.0f)) * speed * dt;
                me.y += ((input.down(SDL_SCANCODE_S) ? 1.0f : 0.0f) - (input.down(SDL_SCANCODE_W) ? 1.0f : 0.0f)) * speed * dt;
            }
            me.x = std::fmin(std::fmax(me.x, 0.0f), ARENA_W - SQUARE);
            me.y = std::fmin(std::fmax(me.y, 0.0f), ARENA_H - SQUARE);
            me.shownX = me.x;
            me.shownY = me.y;

            sendTimer += dt;
            if (sendTimer >= 1.0f / 30.0f) {                     // 30 mal pro Sekunde, nicht jeden Frame
                sendTimer = 0;
                ByteWriter wr;
                wr.u8(MSG_POS);
                wr.f32(me.x);
                wr.f32(me.y);
                net.send(Net::SERVER, 1, wr, false);             // unzuverlaessig: verlorene Positionen sind egal, die naechste kommt gleich
            }
        }

        // ---------- Server: Zustand an alle verteilen ----------
        if (isServer) {
            stateTimer += dt;
            if (stateTimer >= 1.0f / 20.0f && !players.empty()) {     // 20 mal pro Sekunde
                stateTimer = 0;
                ByteWriter wr;
                wr.u8(MSG_STATE);
                wr.u8((Uint8)players.size());
                for (auto& [id, p] : players) {
                    wr.u8((Uint8)id);
                    wr.f32(p.x);
                    wr.f32(p.y);
                }
                net.broadcast(1, wr, false);
            }
            for (auto& [id, p] : players) { p.shownX = p.x; p.shownY = p.y; }
        } else {
            // Fremde Quadrate weich zur Zielposition gleiten lassen (sonst ruckeln sie bei 20 Updates pro Sekunde)
            for (auto& [id, p] : players) {
                if (id == myId) continue;
                float k = std::fmin(1.0f, dt * 15.0f);
                p.shownX += (p.x - p.shownX) * k;
                p.shownY += (p.y - p.shownY) * k;
            }
        }

        // Datenmenge pro Sekunde
        statTimer += dt;
        if (statTimer >= 1.0f) {
            Uint32 s = net.bytesSent(), r = net.bytesReceived();
            sentPerSec = (int)(s - lastSent);
            recvPerSec = (int)(r - lastRecv);
            lastSent = s; lastRecv = r;
            statTimer = 0;
        }

        // ---------- 2D / GUI ----------
        ui.begin((float)w, (float)h);
        gui.begin(input.mousePosX(), input.mousePosY(), input.mouseDown(SDL_BUTTON_LEFT));

        gui.panel(isServer ? "Server" : "Client", 20, 20, 260, isServer ? 330 : 370);
        gui.label(std::string("Port: ") + std::to_string(port));
        gui.label(status);
        gui.label("Spieler: " + std::to_string((int)players.size()));
        if (isClient) {
            gui.label("Meine ID: " + (myId >= 0 ? std::to_string(myId) : std::string("-")));
            gui.label("Ping: " + std::to_string(net.pingMs(Net::SERVER)) + " ms");
        } else {
            gui.label("Verbunden: " + std::to_string(net.connectedCount()));
        }
        gui.label("Senden: " + std::to_string(sentPerSec) + " B/s");
        gui.label("Empfang: " + std::to_string(recvPerSec) + " B/s");
        if (gui.button("Beenden")) quit = true;

        // Spielfeld
        ui.rect(ARENA_X, ARENA_Y, ARENA_W, ARENA_H, glm::vec4(0.08f, 0.1f, 0.14f, 1));
        ui.rectOutline(ARENA_X, ARENA_Y, ARENA_W, ARENA_H, 2, glm::vec4(0.5f, 0.55f, 0.65f, 1));
        for (auto& [id, p] : players) {
            float x = ARENA_X + p.shownX, y = ARENA_Y + p.shownY;
            ui.rect(x, y, SQUARE, SQUARE, colorOf(id));
            if (id == myId) ui.rectOutline(x - 3, y - 3, SQUARE + 6, SQUARE + 6, 2, glm::vec4(1, 1, 1, 1));
            ui.text(x + 8, y + 8, std::to_string(id), glm::vec4(0, 0, 0, 1), 2.0f);
        }
        if (isClient) ui.text(20, (float)h - 30, autoMove ? "auto: Quadrat laeuft von selbst" : "WASD: bewegen", glm::vec4(1, 1, 1, 0.9f), 2.0f);

        if (gpu.colcoms()) {
            if (gpu.getPic()) {
                ui.upload(gpu);
                gpu.beginPass({0.03f, 0.04f, 0.06f, 1.0f});
                ui.draw(gpu);
                gpu.endPass();
            }
            gpu.subGpu();
        }
        return true;
    });
    return 0;     // Zerstoerung rueckwaerts: net (trennt freundlich), gui, ui, gpu, window
}
