# Prompt / Kontext fuer einen AI-Agent: Game-Engine "engine_neu"

Du arbeitest an einer **reinen Game Engine** in C++20 (kein Spiel im selben Projekt).
Der Besitzer (Bela) lernt dabei Schritt fuer Schritt, schreibt deutsch, mag kurze direkte Antworten
und mischt englische Fachbegriffe ein. Lies zuerst `befehle.md`: dort steht jede Funktion, welche
Variablen was halten, warum und was sie tut. **Lies danach die betroffenen Dateien, bevor du etwas aenderst.**

## Technik

- Sprache C++20, Build mit **CMake + Ninja**, Compiler **clang** (MSYS2 ucrt64) auf Windows. Editor des Besitzers: nvim.
- **SDL3** (Fenster, Input, Audio, GPU) mit **SDL_GPU** (Vulkan/SPIR-V), **GLM** (Mathe, `GLM_FORCE_DEPTH_ZERO_TO_ONE`),
  **stb_image**, **stb_easy_font**, **stb_vorbis**, **cgltf** (glTF). Alle per FetchContent, auf feste Versionen gepinnt.
- Shader sind GLSL 450 in `shaders/`, werden von CMake mit `glslc` zu `.spv` neben die .exe kompiliert.
- Bauen: `cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release`, dann `cmake --build build`. Ergebnis in `build/bin/`.

## Ordner (und wohin neuer Code gehoert)

```
src/core/      mainloop            Schleife, Zeit (dt), Input pro Frame
src/platform/  window, input       Fenster und Eingabe (SDL)
src/render/    gpu, mesh, texture, camera, transform, object, shapes, draw2d, skinmesh (SkinVertex, SkinnedMesh)
src/assets/    model, skinmodel    glTF (.glb/.gltf) laden; skinmodel = mit Skelett und Animationen
src/anim/      skeleton, animator  Skelett-Daten, Clips, Animator (reine Rechnung, ohne GPU)
src/audio/     sound, audio        Sounds laden (.wav/.ogg), abspielen und mischen
src/net/       net, bytes          Netzwerk (ENet, UDP): Transport, ByteWriter/ByteReader. Optional: -DENGINE_NET=OFF
gamelib/       gui                 Hilfs-Library fuers SPIEL (GUI, spaeter Kollision, Lichtverwaltung)
examples/      *.cpp               kleine Demos (camdemo, modeldemo, skeldemo, matrix, ...)
tests/         anim_test.cpp       Test fuer Skelett/Animator/Loader (Fenster + GPU noetig)
tools/         *.py                Generatoren fuer Testdaten (figur.glb, skin.glb, Audio)
shaders/ assets/
```

**Trennung Engine / gamelib (wichtig):**
- **Engine** = alles, was in GPU-Pipeline, Shader, Vertex-Format, Fenster/SDL oder Audio-Geraet greift.
- **gamelib** = Bausteine, die nur die Engine-Funktionen benutzen (z.B. `Gui` malt ueber `Draw2D`, bekommt nur Zahlen).
  Geplant: Kollision, Lichtverwaltung. Die gamelib haengt von der Engine ab, **nie umgekehrt**.
- Die Engine gibt **keine Steuerung vor**: keine Tasten, kein "W = vorwaerts" in `src/`. Das steht nur in `examples/` bzw. im Spiel.
  Die `Camera` bekommt nur Zahlen (`look(dx,dy)`, `move(fwd,side,lift,dt)`).
- Netzwerk: die Engine hat nur den **Transport** (`Net`, ENet). Das Spiel-Protokoll (was synchronisiert wird, Vorhersage, Lobby) gehoert in die gamelib bzw. das Spiel.
- Physik (Jolt), Dear ImGui und der Editor kommen spaeter, der Editor zuletzt.

## Frame-Ablauf (Reihenfolge ist Pflicht)

```
Mainloop::run([&](float dt, const Input& in){
    ui.begin(w, h);   gui.begin(mx, my, down);   ...Widgets...     // 2D nur SAMMELN
    audio.update();                                                 // jeden Frame
    gpu.colcoms();            // Command Buffer holen
    gpu.getPic();             // Swapchain-Bild + Depth Buffer (bei Resize neu)
    ui.upload(gpu);           // VOR beginPass (Copy Pass geht nicht im Render Pass)
    gpu.beginPass(farbe);
    gpu.draw(object, viewProj) ...   // 3D
    ui.draw(gpu);             // 2D ZULETZT, liegt oben
    gpu.endPass();  gpu.subGpu();
    return true;              // false = beenden
});
```

## Wichtige Klassen (Kurzform, Details in `befehle.md`)

- `Window` (`setAll(name,w,h,flags)`, `init()`, `handle()`), `Input` (`down/pressed/released(scancode)`, `mouseX/Y` = Bewegung dieses Frames,
  `mousePosX/Y` = Position im Fenster, `mouseDown(button)`).
- `Gpu`: `start`, `colcoms`, `getPic`, `beginPass`, `draw(mesh|object, ...)`, `endPass`, `subGpu`, `getDevice/getCmd/getPass`.
  Pipeline: Depth Test LESS, Cull back, CCW = Vorderseite. Vertex = `{x,y,z, r,g,b, u,v}`, Mvp als Vertex-Uniform.
- `Mesh` (Vertex+Index Buffer, `Uint16`), `Texture` (`load`, `loadFromMemory`, `create`), `Transform` (T*Ry*Rx*Rz*S), `Object` (zeigt nur auf Mesh/Texture),
  `shapes` (`cubeData()`, `quadData()`), `Model` (laedt glTF zu EINEM Mesh + erste Textur).
- Skelett-Animation: `SkinnedModel::load` (erste Skin + alle Clips), `Animator` (`setData`, `play`, `update(dt)`, `setTime`, `bones()`), `SkinnedObject` + `gpu.draw(skinnedObj, viewProj)`.
  Zweite Pipeline mit `skin.vert` (Bone-Uniform, `MAX_BONES` 64, max. 4 Joints pro Ecke). Die Pose ist eine reine Funktion von (Clip, Zeit):
  Spielzustand/Server speichert hoechstens "Animation X, Zeit T", die Matrizen berechnet nur der Client (`Animator::evaluate`, ohne GPU testbar).
- `Draw2D`: `rect`, `rectOutline`, `image`, `imageRegion`, `text` (nur ASCII), Pixel-Koordinaten, (0,0) oben links.
- `Audio`: `start`, `update`, `play(sound,vol,pitch,loop)`, `playMusic`, `stop*`, Master/SFX/Musik-Lautstaerke, max. 32 Stimmen.
- `Net`: `startServer`/`startClient`+`connect`, jeden Frame `while(net.poll(ev))`, `send(peer,channel,writer,reliable)`, `broadcast`. Pakete mit `ByteWriter`/`ByteReader` (immer `ok()` pruefen, Eingaben von aussen nie blind vertrauen).
- `gamelib/Gui`: Immediate Mode: `begin`, `panel`, `label`, `button`, `checkbox`, `slider`. Widgets jeden Frame in gleicher Reihenfolge.

## Regeln, die leicht kaputtgehen

- **Zerstoerungsreihenfolge** (Destruktoren laufen rueckwaerts): `Window` zuerst anlegen (ruft `SDL_Quit`), dann `Gpu`, dann alles mit GPU-Speicher
  (`Draw2D`, `Mesh`, `Texture`, `Model`, `SkinnedModel`), `Sound` vor `Audio`. GPU-Ressourcen muessen vor `SDL_DestroyGPUDevice` sterben.
- SDL_GPU Shader-Sets: Vertex-Uniforms **set=1**, Fragment-Samplers **set=2**, Fragment-Uniforms **set=3**. `num_uniform_buffers`/`num_samplers`
  muessen beim Shader-Erzeugen stimmen, sonst Vulkan-Validation-Fehler.
- Koordinaten: glTF und Engine rechtshaendig, Y oben, UV (0,0) oben links: **nichts umdrehen**. Textur-Pfade sind relativ zur .exe (`SDL_GetBasePath()`).
- Ninja baut kopierte Dateien mit altem Zeitstempel nicht neu: bei seltsamen Linker-Fehlern `.obj` und `libengine.a` loeschen.
- Ein Sound darf nicht freigegeben werden, solange er laeuft. `Gui`/Widgets: nur Zahlen rein, kein SDL.

## So arbeitest du

1. Kleine Schritte, genau eine Sache pro Schritt. Erst Code, dann **bauen und ausfuehren/testen** (Screenshot, Log, Messung). Keine ungetesteten Behauptungen.
2. Stil des Besitzers: Klassen mit `public:` zuerst, dann `private:`, Variablen mit dem Kommentar `//Private Variable`, logische **deutsche Kommentare**,
   die erklaeren *warum*. Anfaengerfreundlich erklaeren, kurz.
3. **Alles dokumentieren**: jede neue Funktion/Variable/Klasse kommt in `befehle.md` (Befehl, Variablen, warum, was). Code und Doku zusammen liefern.
4. Nichts Bestehendes kaputtmachen: alle Examples muessen weiter bauen. Nicht ungefragt umbenennen oder umbauen.
5. Aenderungen als einzelne Dateien nennen (welche, wohin). Neue Abhaengigkeiten nur mit festen Versionen und nur wenn noetig.
6. Bei Blender- oder Pet-Projekten (`desktop-pet`) nicht eigenstaendig loslegen, erst fragen.

## Roadmap-Stand

Core fertig: Fenster, Mainloop+Input, GPU, Matrizen, Mesh, Depth Buffer, Kamera, Texturen, Transform/Object/Formen, glTF, 2D+Text, Audio, Netzwerk-Transport (ENet) (+ GUI in der gamelib).
Offen (Reihenfolge): Licht und Normalen (Engine: ein Richtungslicht + Umgebungslicht im Shader; Lichtverwaltung spaeter in der gamelib),
`Uint32`-Indices, mehrere Materialien pro Modell, TTF-Schrift, Gamepad, Fullscreen/Vsync; danach Dear ImGui, Physik (Jolt), Spiel + gamelib (Kollision), Editor zuletzt.
