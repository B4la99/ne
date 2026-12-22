# Befehlsliste der Engine

Diese Datei hat **zwei Teile**:

- **Teil A: Unsere Klassen** (ab hier). Jede Klasse und jede Funktion, die wir selbst geschrieben haben: Befehl, wo die Variablen stehen und was sie halten, warum es das gibt, was die Funktion macht.
- **Teil B: SDL-Befehle im Detail** (ab Kapitel 1). Zum Nachschlagen, welche SDL-Funktionen unsere Klassen benutzen und wie deren Strukturen (`...CreateInfo`) aufgebaut sind.
- Neuere Kapitel (10 bis 12b) beschreiben die jeweilige Klasse direkt mit Funktionen **und** Innenleben. Sie gehören zu Teil A und sind unten im Verzeichnis aufgelistet.

Spalten in den Tabellen: **Befehl** | **Variablen (was steht wo)** | **Warum / was er macht**
Namensregel in SDL: `SDL_Create...` erzeugt etwas, `SDL_Release...` / `SDL_Destroy...` gibt es wieder frei. Alles, was du erzeugst, musst du selbst freigeben, im Destruktor, in umgekehrter Reihenfolge.

---

# TEIL A: Unsere Klassen

## Verzeichnis

| Klasse / Datei | Aufgabe | Kapitel |
|---|---|---|
| `Window` (`platform/window`) | Fenster erzeugen | A1 |
| `Input` (`platform/input`) | Tastatur und Maus pro Frame | A2 |
| `Mainloop` (`core/mainloop`) | Schleife, Zeit (`dt`), ruft deinen Frame auf | A3 |
| `Gpu` (`render/gpu`) | Grafikkarte, Pipeline, Depth Buffer, ein Frame zeichnen | A4 |
| `Vertex`, `MeshData`, `Mesh` (`render/mesh`) | Form auf der GPU | A5 |
| `Texture` (`render/texture`) | Bild auf der GPU | A6 |
| `Camera` (`render/camera`) | freie Kamera | A7 |
| `Transform`, `Object`, `shapes` (`render/...`) | Position/Drehung/Größe, ein Ding in der Welt, fertige Formen | A8 |
| Shader `basic.vert` / `basic.frag` | Programme auf der GPU | A9 |
| Typisches `main` und Reihenfolgen | wie alles zusammenpasst | A10 |
| `Model` | glTF-Modelle laden | Kapitel 10 |
| `Draw2D` | 2D, Bilder, Text | Kapitel 11 |
| `Gui` (gamelib) | Buttons, Slider, Panels | Kapitel 11b |
| `Sound`, `Audio` | Töne | Kapitel 12 |
| `Net`, `ByteWriter`, `ByteReader` | Netzwerk (ENet) | Kapitel 12b |
| `Skeleton`, `Animator`, `SkinnedModel`, `SkinnedMesh` | Skelett-Animation (Skinning) | Kapitel 13 |

---

## A1. `Window`  (`platform/window.hpp/.cpp`)

**Was:** Erzeugt das Fenster. Mehr nicht. Es wird **vor** allem anderen angelegt und stirbt als **Letztes**, weil sein Destruktor `SDL_Quit()` aufruft.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Window w;` | `name` = `"default"`, `w`/`h` = 0, `uf` = 0 (Flags), `window` = nullptr | Standardwerte. Kopieren verboten (`= delete`), sonst würde das Fenster doppelt zerstört |
| `w.setAll(name, breite, hoehe, flags)` | `name` = Titel, `breite`/`hoehe` in Pixeln (**0 = ganzer nutzbarer Bildschirm**), `flags` = `SDL_WindowFlags` (z.B. `SDL_WINDOW_RESIZABLE`, 0 = keine) | alle vier Einstellungen auf einmal |
| `w.setName(text)`, `setWidth(n)`, `setHeight(n)`, `setUF(flags)` | wie oben, einzeln | einzelne Einstellung. **Wirken nur vor `init()`** |
| `w.init()` | benutzt `name`, `w`, `h`, `uf`, schreibt `window` | `SDL_Init(SDL_INIT_VIDEO)`; ist `w` oder `h` 0, wird `autoreso()` aufgerufen; dann `SDL_CreateWindow`. Gibt `false` + Log bei Fehler |
| `w.handle()` | gibt `SDL_Window*` | das rohe SDL-Fenster, das `Gpu::start`, `SDL_GetWindowSizeInPixels` usw. brauchen. **Das Fenster gehört weiter der `Window`-Klasse** |
| `autoreso()` (private) | liest `SDL_GetDisplayUsableBounds` des Hauptbildschirms, füllt `w`/`h` wenn 0 | "nutzbarer Bereich" = ohne Taskbar |
| `~Window()` | | `SDL_DestroyWindow(window)`, dann `SDL_Quit()` |

Audio und Netzwerk starten ihre SDL-Teile selbst (`SDL_InitSubSystem`), `Window` startet nur Video.

## A2. `Input`  (`platform/input.hpp/.cpp`)

**Was:** Merkt sich, welche Tasten **gehalten**, in **diesem Frame gedrückt** oder in **diesem Frame losgelassen** wurden, plus die Mausbewegung dieses Frames. Die Engine gibt **keine Tasten vor**: die Zuordnung ("W = vorwärts") steht im Example bzw. Spiel.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `beginFrame()` | `justPressed`, `justReleased` (alle auf false), `dx`, `dy` (auf 0) | **am Anfang jedes Frames**, vor den Events. Löscht das, was nur einen Frame lang gilt. (Das macht `Mainloop` für dich) |
| `handleEvent(e)` | `e` = ein `SDL_Event` | **für jedes Event.** `KEY_DOWN` (ohne `repeat`) -> `held` + `justPressed`; `KEY_UP` -> `held` false + `justReleased`; `MOUSE_MOTION` -> `dx += xrel`, `dy += yrel` |
| `down(SDL_SCANCODE_W)` | `held[scancode]` | wird die Taste **gerade gehalten**? (Bewegung) |
| `pressed(scancode)` | `justPressed[scancode]` | wurde sie **in diesem Frame gedrückt**? (einmalige Aktionen: Springen, Menü) |
| `released(scancode)` | `justReleased[scancode]` | in diesem Frame losgelassen |
| `mouseDown(SDL_BUTTON_LEFT)` | `button` = 1 links, 2 mitte, 3 rechts | Maustaste gerade gehalten (fragt `SDL_GetMouseState` ab) |
| `mousePosX()`, `mousePosY()` | in Fensterpixeln, (0,0) oben links | **Position** des Zeigers (GUI, Klicks) |
| `mouseX()`, `mouseY()` | `dx`, `dy` | **Bewegung** in diesem Frame (Kamera). Nur sinnvoll im "relative mouse mode" |
| private Variablen | `held`, `justPressed`, `justReleased` = `std::array<bool, SDL_SCANCODE_COUNT>`, `dx`, `dy` = `float` | Zustand. Index = `SDL_Scancode` |

Scancode = **physische** Taste (W sitzt immer links oben, auch bei anderem Layout).

## A3. `Mainloop`  (`core/mainloop.hpp/.cpp`)

**Was:** Die Schleife, die das Programm am Laufen hält. Du gibst ihr eine Funktion (`frame`), sie ruft sie jeden Durchlauf auf.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Mainloop loop;` | `input` (eigenes `Input`), `last` (Zeit des letzten Frames, ns), `dt` (Sekunden seit letztem Frame) | |
| `loop.run(frame)` | `frame` = `std::function<bool(float dt, const Input& input)>` | läuft, bis `frame` **false** zurückgibt oder das Fenster geschlossen wird. Ablauf pro Durchlauf: `getTime()` -> `input.beginFrame()` -> alle Events holen (`SDL_EVENT_QUIT` beendet, sonst `input.handleEvent(e)`) -> `frame(dt, input)` |
| `getTime()` (private) | `now = SDL_GetTicksNS()`, `dt = (now - last) / 1e9f`, `last = now` | Zeit in Sekunden. `1e9` = Nanosekunden pro Sekunde |

Die Geschwindigkeit der Schleife bestimmt die Bildwiederholrate (SDL_GPU wartet beim Präsentieren auf den Monitor). **Alle Bewegung mit `dt` multiplizieren**, dann ist sie auf jedem Rechner gleich schnell: `pos += speed * dt`.

Benutzung: `loop.run([&](float dt, const Input& in){ ...; return true; });` `[&]` = die Lambda darf deine Variablen aus `main` benutzen.

## A4. `Gpu`  (`render/gpu.hpp/.cpp`)

**Was:** Besitzt die Grafikkarte (`SDL_GPUDevice`), die Pipeline (Shader + Einstellungen), den Depth Buffer und zeichnet einen Frame. Kopieren verboten.

### Frei stehende Funktion

| Befehl | Variablen | Warum / was |
|---|---|---|
| `loadShader(device, "basic.vert.spv", stage, uniforms, samplers)` | `stage` = `SDL_GPU_SHADERSTAGE_VERTEX` / `FRAGMENT`; `uniforms` = Anzahl `uniform`-Blöcke im Shader; `samplers` = Anzahl Texturen im Shader | liest die `.spv`-Datei (Pfad ab dem Ordner der .exe), baut `SDL_GPUShaderCreateInfo` (`entrypoint = "main"`, `format = SPIRV`), gibt `SDL_GPUShader*` oder `nullptr`. Stimmen `uniforms`/`samplers` nicht mit dem Shader überein -> Vulkan-Validation-Fehler |

### Einrichten (einmal)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `start(win)` | `window = win` (gehört `Window`), `device`, `depthFormat` | `SDL_CreateGPUDevice(SPIRV, true, NULL)` (true = Debug-Meldungen), `SDL_ClaimWindowForGPUDevice` (Gerät darf in dieses Fenster zeichnen). Depth-Format: `D32_FLOAT`, falls nicht unterstützt `D24_UNORM`. Dann `createPipeline()` und die weiße Textur `white` (1x1 Pixel) |
| `createPipeline()` (private) | `pipeline` | lädt `basic.vert.spv` (1 Uniform) und `basic.frag.spv` (1 Sampler). Vertex-Layout: 3 Attribute (Position `FLOAT3` bei `offsetof(Vertex, x)`, Farbe `FLOAT3` bei `r`, UV `FLOAT2` bei `u`), `pitch = sizeof(Vertex)`. Depth Test `LESS` mit Schreiben. `cull_mode = BACK`, `front_face = COUNTER_CLOCKWISE`. Danach Shader freigeben |
| `createDepth(w, h)` (private) | `depth`, `depthW`, `depthH` | neuer Depth Buffer in Fenstergröße (alter wird vorher freigegeben) |
| `getDevice()` | gibt `device` | für `Mesh::create`, `Texture::load`, `Draw2D::create` usw. |
| `getCmd()`, `getPass()` | `cmd` (gilt ab `colcoms()`), `pass` (gilt zwischen `beginPass` und `endPass`) | für Klassen, die selbst in den Frame zeichnen (`Draw2D`) |
| `getDepthFormat()`, `getColorFormat()` | | damit andere Pipelines zum Render Pass passen |

### Ein Frame (immer in dieser Reihenfolge)

| Schritt | Befehl | Variablen | Warum / was |
|---|---|---|---|
| 1 | `colcoms()` | `cmd` | holt einen Command Buffer (= Befehlsliste, wird gesammelt und später auf einmal abgeschickt). `false` = nicht zeichnen |
| 2 | `getPic()` | `screen` (Bild des Frames), `w`, `h` | `SDL_WaitAndAcquireGPUSwapchainTexture`. **`false` bei minimiertem Fenster** (dann nicht zeichnen). Ändert sich die Fenstergröße (`w != depthW`), wird der Depth Buffer neu erzeugt |
| 3 | `beginPass(farbe)` | `farbe` = `SDL_FColor{r,g,b,a}` 0..1 | startet den Render Pass: Bild mit `farbe` füllen (`LOADOP_CLEAR`), Depth Buffer auf 1.0 (ganz weit weg), Ergebnis behalten (`STOREOP_STORE`), Pipeline binden |
| 4 | `draw(obj, viewProj)` | `obj` = `Object`, `viewProj` = `proj * view` der Kamera | **der normale Weg.** Matrix = `viewProj * obj.transform.matrix()`. Ohne Textur nimmt es `white`. Ohne `mesh` passiert nichts |
| 4 | `draw(mesh, tex, mvp)` | `mvp` = fertige Matrix | ein Mesh mit Textur, beliebig oft pro Frame. Schickt `mvp` per `SDL_PushGPUVertexUniformData(cmd, 0, ...)` (**für jedes Objekt neu**, weil das Uniform für alle folgenden Draws gilt), bindet die Textur, zeichnet |
| 4 | `draw(mesh, mvp)` | | wie oben mit weißer Textur |
| 5 | `endPass()` | | `SDL_EndGPURenderPass`, `pass = nullptr` |
| 6 | `subGpu()` | | `SDL_SubmitGPUCommandBuffer(cmd)`: abschicken. **Immer aufrufen, auch wenn `getPic()` false war** |

### Aufräumen

`~Gpu()` in dieser Reihenfolge: `white.destroy()`, Depth Buffer, Pipeline, `SDL_ReleaseWindowFromGPUDevice`, **dann erst** `SDL_DestroyGPUDevice`. Alles, was Speicher auf der GPU hält (`Mesh`, `Texture`, `Model`, `Draw2D`), muss **vorher** zerstört werden. Deshalb in `main` **nach** `Gpu` anlegen (Destruktoren laufen rückwärts).

### Variablen von `Gpu`

| Variable | Typ | Was steht drin |
|---|---|---|
| `window` | `SDL_Window*` | das Fenster (gehört `Window`) |
| `device` | `SDL_GPUDevice*` | die Grafikkarte |
| `pipeline` | `SDL_GPUGraphicsPipeline*` | Shader + alle Einstellungen, einmal gebaut |
| `cmd` | `SDL_GPUCommandBuffer*` | Befehlsliste dieses Frames |
| `screen` | `SDL_GPUTexture*` | das Bild dieses Frames (nullptr bei minimiertem Fenster) |
| `pass` | `SDL_GPURenderPass*` | läuft nur zwischen `beginPass` und `endPass` |
| `white` | `Texture` | 1x1 weißer Pixel für Objekte ohne Textur |
| `depth` | `SDL_GPUTexture*` | Tiefenwert pro Pixel |
| `depthFormat`, `depthW`, `depthH` | | Format und Größe des Depth Buffers |

## A5. `Vertex`, `MeshData`, `Mesh`  (`render/mesh.hpp/.cpp`)

**Was:** Eine Form (Dreiecke) im Speicher der Grafikkarte.

| Name | Inhalt | Warum / was |
|---|---|---|
| `struct Vertex` | `float x,y,z` (Position), `float r,g,b` (Farbe = Tönung, **weiß (1,1,1) zeigt die Textur unverändert**), `float u,v` (Textur-Koordinate, **0,0 = oben links**) | eine Ecke, 8 floats = 32 Bytes. **Die Reihenfolge muss zum Layout in `createPipeline` und zu `basic.vert` passen** |
| `struct MeshData` | `std::vector<Vertex> vertices`, `std::vector<Uint16> indices` | Rohdaten einer Form, noch nicht auf der GPU (kommen aus `shapes`, `Model` oder von dir) |
| `mesh.create(dev, vertices, indices)` | `dev` = `gpu.getDevice()`; Indices: je 3 = ein Dreieck, **gegen den Uhrzeigersinn** von vorne | **einmal** aufrufen. 1) `vertexBuffer` + `indexBuffer` auf der GPU, 2) Transfer Buffer, 3) Daten reinkopieren (erst Vertices, dahinter Indices), 4) Copy Pass: Transfer -> GPU. `false` bei leeren Daten oder zweitem Aufruf |
| `mesh.create(dev, data)` | `data` = `MeshData` | dasselbe, z.B. `create(dev, cubeData())` |
| `mesh.draw(pass)` | | **macht `Gpu::draw` für dich.** Bindet Vertex- und Index Buffer, `SDL_DrawGPUIndexedPrimitives(pass, indexCount, 1, 0, 0, 0)` |
| `~Mesh()` | | gibt beide Buffer frei. Kopieren verboten |
| Variablen | `device` (gemerkt, gehört `Gpu`), `vertexBuffer`, `indexBuffer`, `indexCount` | |

Grenze: **`Uint16`-Indices** = höchstens 65535 Vertices pro Mesh.

## A6. `Texture`  (`render/texture.hpp/.cpp`)

**Was:** Ein Bild auf der GPU, plus ein **Sampler** (= wie das Bild gelesen wird).

| Befehl | Variablen | Warum / was |
|---|---|---|
| `tex.load(dev, "assets/test.png", smooth=false)` | `file` ab dem Ordner der .exe; `smooth` false = harte Pixel (`NEAREST`, Pixel-Look), true = weich (`LINEAR`) | Datei lesen (`SDL_LoadFile`), dann `loadFromMemory`. PNG, JPG usw. (stb_image) |
| `tex.loadFromMemory(dev, data, size, smooth)` | `data`/`size` = die **komprimierten** Bytes einer PNG/JPG im Speicher | `stbi_load_from_memory(..., 4)` (immer RGBA), dann `create`. Gebraucht für Bilder in `.glb`-Dateien |
| `tex.create(dev, w, h, rgba, smooth)` | `rgba` = `w * h * 4` Bytes (je Pixel r,g,b,a) | 1) Textur `R8G8B8A8_UNORM`, 2) Sampler (`REPEAT` in u, v, w = außerhalb 0..1 wiederholen), 3) Transfer Buffer, 4) Copy Pass. Kein Mipmapping. Bei Fehler wird alles wieder freigegeben |
| `tex.bind(pass, slot=0)` | `slot` = welcher Sampler im Fragment Shader | `SDL_BindGPUFragmentSamplers` mit `{texture, sampler}`. Macht `Gpu::draw` für dich |
| `tex.destroy()` | | gibt Sampler und Textur frei (macht auch der Destruktor). **Vor `SDL_DestroyGPUDevice`** |
| Variablen | `device` (gemerkt), `texture`, `sampler` | Kopieren verboten |

## A7. `Camera`  (`render/camera.hpp/.cpp`)

**Was:** Freie Kamera (Fly-Cam). Bekommt **nur Zahlen** (Mausbewegung, Eingaben -1..1), keine Tasten.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `setPosition(vec3)`, `setSpeed(s)`, `setSensitivity(s)`, `setFov(grad)` | `pos`, `speed` (4.0, Einheiten pro Sekunde), `sens` (0.0025, Radiant pro Pixel), `fov` (60 Grad) | Einstellungen |
| `look(dx, dy)` | `dx`, `dy` = `input.mouseX()/mouseY()` | `yaw += dx * sens` (Maus rechts = nach rechts drehen), `pitch -= dy * sens` (Maus hoch = nach oben schauen). `pitch` auf ±89 Grad begrenzt (bei 90 gäbe es kein "rechts" mehr) |
| `move(fwd, side, lift, dt)` | je -1..1: vor/zurück, rechts/links, hoch/runter; `dt` in Sekunden | Eingabe-Vektor wird auf Länge 1 gebracht (**diagonal nicht schneller**), dann `pos += (right*side + up*lift + forward*fwd) * speed * dt` |
| `forward()` | `yaw`, `pitch` | Blickrichtung (Länge 1): `(sin(yaw)*cos(pitch), sin(pitch), -cos(yaw)*cos(pitch))`. `yaw = 0` schaut nach **-Z** |
| `right()` | | `normalize(cross(forward, (0,1,0)))` |
| `view()` | | `glm::lookAt(pos, pos + forward, up)`: schiebt die Welt so, dass die Kamera im Ursprung steht |
| `proj(aspect)` | `aspect` = Breite / Höhe | `glm::perspective(radians(fov), aspect, nearPlane, farPlane)` (0.1 bis 100) |
| `position()` | | `pos` |
| Variablen | `pos`, `yaw`, `pitch`, `speed`, `sens`, `fov`, `nearPlane`, `farPlane` | |

Im Frame: `viewProj = cam.proj(w / (float)h) * cam.view();`, jedes Objekt wird mit `viewProj * transform.matrix()` gezeichnet (macht `Gpu::draw`). Reihenfolge: **von rechts nach links lesen**: erst Modell-Matrix, dann view, dann proj.

## A8. `Transform`, `Object`, `shapes`  (`render/transform.hpp`, `object.hpp`, `shapes.hpp/.cpp`)

| Name | Variablen | Warum / was |
|---|---|---|
| `struct Transform` | `pos` (vec3, Welt), `rot` (vec3, **Radiant** um X, Y, Z), `scale` (vec3, 1 = Originalgröße) | wo steht ein Ding, wie gedreht, wie groß |
| `transform.matrix()` | | die Model-Matrix = `T * Ry * Rx * Rz * S`. Von rechts nach links: erst skalieren, dann drehen, dann verschieben |
| `struct Object` | `mesh` (`const Mesh*`), `texture` (`const Texture*`, nullptr = weiß), `transform` | ein Ding in der Welt. **Besitzt weder Mesh noch Texture**, zeigt nur darauf: 100 Würfel teilen sich eine Form und ein Bild. Mesh/Texture müssen **länger leben** als alle Objects, die darauf zeigen |
| `cubeData()` | | `MeshData` eines Würfels 1x1x1, Mitte im Ursprung, **24 Vertices** (jede Seite braucht eigene UVs) und 36 Indices, weiß, jede Seite zeigt das ganze Bild |
| `quadData(uvRepeat=1)` | `uvRepeat` = wie oft das Bild wiederholt wird | Fläche 1x1 in der XY-Ebene, Vorderseite zeigt nach +Z. **Boden:** `rot.x = -pi/2` (liegt flach, Vorderseite oben), `scale = (breite, tiefe, 1)`, `quadData(20)` für 20 Wiederholungen |

Einen Würfel in die Welt stellen:
```cpp
Mesh cube;  cube.create(gpu.getDevice(), cubeData());      // einmal
Object o;   o.mesh = &cube;  o.texture = &tex;  o.transform.pos = {0, 1, -5};
...                                                          // jeden Frame:
o.transform.rot.y += dt;                                    // drehen
gpu.draw(o, viewProj);                                      // zwischen beginPass und endPass
```

## A9. Shader `basic.vert` / `basic.frag`  (`shaders/`)

GLSL 450, CMake kompiliert sie mit `glslc` zu `.spv` neben die .exe. SDL_GPU legt fest: **Vertex-Uniforms = `set 1`, Fragment-Samplers = `set 2`, Fragment-Uniforms = `set 3`**.

| Teil | Inhalt | Warum / was |
|---|---|---|
| `basic.vert` Eingänge | `location 0` `vec3 pos`, `location 1` `vec3 inColor`, `location 2` `vec2 inUV` | kommen aus dem Vertex Buffer, **Reihenfolge = `Vertex` und Attribute in `createPipeline`** |
| `basic.vert` Uniform | `layout(set=1, binding=0) uniform Camera { mat4 mvp; }` | die Matrix, die `Gpu::draw` mit `SDL_PushGPUVertexUniformData` schickt |
| `basic.vert` Arbeit | `gl_Position = mvp * vec4(pos, 1.0)`; `color`/`uv` an den Fragment Shader | rechnet jede Ecke an ihren Platz auf dem Bildschirm |
| `basic.frag` | `layout(set=2, binding=0) uniform sampler2D tex;` `outColor = texture(tex, uv) * vec4(color, 1.0)` | Pixel aus dem Bild, getönt mit der Vertex-Farbe |
| `ui.vert` / `ui.frag` | siehe Kapitel 11 | 2D mit Orthogonal-Matrix und Alpha |

## A10. Typisches `main` und die Reihenfolgen

```cpp
Window window;   window.setAll("titel", 1280, 720, 0);   window.init();     // 1. zuerst, stirbt zuletzt
Gpu gpu;         gpu.start(window.handle());                                // 2.
Mesh cube;       cube.create(gpu.getDevice(), cubeData());                  // 3. alles mit GPU-Speicher NACH Gpu
Texture tex;     tex.load(gpu.getDevice(), "assets/test.png");
Camera cam;      cam.setPosition({0, 2, 8});
Object o;        o.mesh = &cube;  o.texture = &tex;

Mainloop loop;
loop.run([&](float dt, const Input& in) {
    if (in.pressed(SDL_SCANCODE_ESCAPE)) return false;                      // beenden
    cam.look(in.mouseX(), in.mouseY());                                     // Steuerung steht hier, nicht in der Engine
    cam.move(in.down(SDL_SCANCODE_W) - in.down(SDL_SCANCODE_S), in.down(SDL_SCANCODE_D) - in.down(SDL_SCANCODE_A), 0, dt);

    int w, h;  SDL_GetWindowSizeInPixels(window.handle(), &w, &h);
    if (w == 0 || h == 0) return true;                                      // minimiert
    glm::mat4 viewProj = cam.proj((float)w / h) * cam.view();

    if (gpu.colcoms()) {
        if (gpu.getPic()) {
            gpu.beginPass({0.0f, 0.5f, 0.5f, 1.0f});
            gpu.draw(o, viewProj);
            gpu.endPass();
        }
        gpu.subGpu();                                                       // IMMER
    }
    return true;
});
```

| Was | Regel |
|---|---|
| **Anlegen** | `Window` -> `Gpu` -> `Draw2D`, `Mesh`, `Texture`, `Model` -> `Sound` -> `Audio`/`Net` |
| **Zerstören** | automatisch rückwärts: Audio/Net, Sound, GPU-Ressourcen, `Gpu`, **zuletzt** `Window` (`SDL_Quit`) |
| **Frame** | `colcoms` -> `getPic` -> (`Draw2D::upload`) -> `beginPass` -> `draw` ... -> (`Draw2D::draw`) -> `endPass` -> `subGpu` |
| **Zeit** | alles Bewegen mit `dt` multiplizieren |
| **Wer besitzt was** | `Window` besitzt das Fenster, `Gpu` das Device, `Mesh`/`Texture`/`Model` ihre GPU-Buffer, `Object` **nichts** (zeigt nur) |

---

# TEIL B: SDL-Befehle im Detail (zum Nachschlagen)

Hier steht, **welche SDL-Funktion unsere Klassen aufrufen** und wie ihre Strukturen aufgebaut sind. Kapitel 1 bis 9 gehören zu den Klassen A1 bis A8. Status: ✅ benutzen wir schon, 🔜 kommt noch.

---

## 1. Fenster ✅  (`window.cpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_Init(SDL_INIT_VIDEO)` | Flag sagt, welches Subsystem | startet SDL. Gibt `false` bei Fehler. Muss vor allem anderen kommen. |
| `SDL_CreateWindow(name, w, h, flags)` | `name` = Titel (`c_str()`), `w`/`h` in Pixeln, `flags` = `uf` | erzeugt das Fenster. Gibt `SDL_Window*` oder `nullptr`. |
| `SDL_GetPrimaryDisplay()` | gibt eine Display-ID | welcher Bildschirm ist der Hauptbildschirm |
| `SDL_GetDisplayUsableBounds(id, &rect)` | `rect` (`SDL_Rect`) wird gefüllt: `rect.w`, `rect.h` | nutzbare Fläche ohne Taskbar, für `autoreso()` |
| `SDL_GetWindowSizeInPixels(win, &w, &h)` | `w`, `h` werden gefüllt | echte Pixelgröße (kann bei HiDPI größer sein als die Fenstergröße), für das Seitenverhältnis der Kamera |
| `SDL_DestroyWindow(win)` | `window` | Fenster schließen, im Destruktor |
| `SDL_Quit()` | | SDL beenden, als Letztes |
| `SDL_GetError()` | gibt Text | Fehlermeldung des letzten fehlgeschlagenen Aufrufs |
| `SDL_Log("..%s", x)` | wie `printf` | Ausgabe in die Konsole |

## 2. Mainloop, Zeit, Input ✅  (`mainloop.cpp`, `input.cpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_GetTicksNS()` | gibt `Uint64` Nanosekunden seit SDL-Start | Zeitmessung. `dt = (now - last) / 1e9f` (1e9 = Nanosekunden pro Sekunde) |
| `SDL_PollEvent(&e)` | `e` (`SDL_Event`) wird gefüllt, `e.type` sagt was passiert ist | holt das nächste Ereignis, `false` wenn keins mehr da. In einer `while`-Schleife, jeden Frame. |
| `SDL_EVENT_QUIT` | `e.type` | Fenster wurde geschlossen |
| `SDL_EVENT_KEY_DOWN` / `KEY_UP` | `e.key.scancode` (welche Taste), `e.key.repeat` (Dauerfeuer) | Taste gedrückt / losgelassen. `!e.key.repeat` = nur der erste Druck. |
| `SDL_EVENT_MOUSE_MOTION` | `e.motion.xrel`, `e.motion.yrel` | Mausbewegung seit dem letzten Event |
| `SDL_EVENT_MOUSE_BUTTON_DOWN` | `e.button.button` (z. B. `SDL_BUTTON_LEFT`) | Maustaste gedrückt |
| `SDL_GetKeyboardState(NULL)` | gibt `const bool*`, Index = `SDL_SCANCODE_W` usw. | "wird die Taste gerade gehalten?", ohne Events |
| `SDL_GetMouseState(&x, &y)` | `x`, `y` = Position, Rückgabe = Maustasten als Bits | Mausposition und gehaltene Tasten |
| `SDL_Delay(ms)` | Millisekunden | Pause. Mit VSync nicht mehr nötig. |
| `SDL_SetWindowRelativeMouseMode(win, true)` ✅ | `win` = Fenster, `true` = fangen, `false` = loslassen | Zeiger verschwindet, nur `xrel`/`yrel` zählen. Für die Kamera mit Maus. |

Eigene Klasse `Input`: `down()` = gehalten, `pressed()` = dieser Frame gedrückt, `released()` = dieser Frame losgelassen.

## 3. GPU starten ✅  (`gpu.cpp`, `start()`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_CreateGPUDevice(formate, debug, name)` | `formate` = `SDL_GPU_SHADERFORMAT_SPIRV`, `debug` = `true` (Meldungen an), `name` = `NULL` (automatisch) | wählt Grafikkarte und Backend (Vulkan). Gibt `SDL_GPUDevice*` → Member `device`. |
| `SDL_ClaimWindowForGPUDevice(dev, win)` | `device`, `window` | das Device darf in dieses Fenster zeichnen |
| `SDL_ReleaseWindowFromGPUDevice(dev, win)` | | Gegenstück, im Destruktor |
| `SDL_DestroyGPUDevice(dev)` | | zum Schluss, nachdem alle Buffer, Texturen und Pipelines freigegeben sind |
| 🔜 `SDL_SetGPUSwapchainParameters(dev, win, composition, presentmode)` | `SDL_GPU_SWAPCHAINCOMPOSITION_SDR`, `SDL_GPU_PRESENTMODE_VSYNC` / `MAILBOX` / `IMMEDIATE` | VSync an- oder ausschalten |

## 4. Ein Frame ✅  (`gpu.cpp`)

Reihenfolge, jeden Frame: `colcoms` → `getPic` → `beginPass` → `draw` (beliebig oft) → `endPass` → `subGpu`.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_AcquireGPUCommandBuffer(dev)` | gibt `cmd` | leere Befehlsliste für diesen Frame. Nichts passiert, bevor man sie abschickt. |
| `SDL_WaitAndAcquireGPUSwapchainTexture(cmd, win, &screen, &w, &h)` | `screen` = das Bild, `w`/`h` = seine Größe | holt das Bild, in das gemalt wird. `screen == nullptr` bei minimiertem Fenster → dann nicht zeichnen. Wartet auf VSync. |
| `SDL_BeginGPURenderPass(cmd, &color, 1, &depth)` | `color` (`SDL_GPUColorTargetInfo`), `1` = Anzahl, `depth` (`SDL_GPUDepthStencilTargetInfo`) oder `NULL` | startet einen Block "ab jetzt male ich hierhin". Gibt `pass`. |
| `SDL_EndGPURenderPass(pass)` | | Block beenden |
| `SDL_SubmitGPUCommandBuffer(cmd)` | | schickt die Befehlsliste zur GPU. **Immer** aufrufen, auch wenn `screen` fehlt. |

**`SDL_GPUColorTargetInfo`** (Farbbild des Render Pass)

| Feld | Wert | Bedeutung |
|---|---|---|
| `texture` | `screen` | worauf gemalt wird |
| `clear_color` | `{r, g, b, a}` je 0..1 | Hintergrundfarbe |
| `load_op` | `SDL_GPU_LOADOP_CLEAR` | am Anfang mit `clear_color` füllen (`LOAD` = alten Inhalt behalten) |
| `store_op` | `SDL_GPU_STOREOP_STORE` | am Ende das Ergebnis behalten |

## 5. Shader und Pipeline ✅  (`gpu.cpp`, `shaders/`)

Ablauf: `basic.vert` / `basic.frag` → `glslc` → `.spv` → `SDL_LoadFile` → `SDL_CreateGPUShader` → Pipeline.
(CMake macht das `glslc` jetzt automatisch.)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_GetBasePath()` | gibt den Ordner der `.exe` | Pfad unabhängig davon, von wo du startest |
| `SDL_LoadFile(pfad, &size)` | `size` = Dateigröße, gibt `void*` | liest eine ganze Datei. Danach `SDL_free(ptr)`. |
| `SDL_CreateGPUShader(dev, &info)` | `info` (`SDL_GPUShaderCreateInfo`) | macht aus dem Code ein Shader-Objekt |
| `SDL_CreateGPUGraphicsPipeline(dev, &info)` | `info` (`SDL_GPUGraphicsPipelineCreateInfo`) | verbindet Shader + Einstellungen. Teuer, **einmal** in `start`. |
| `SDL_ReleaseGPUShader(dev, shader)` | | nach dem Pipeline-Bau nicht mehr nötig |
| `SDL_BindGPUGraphicsPipeline(pass, pipeline)` | | "diese Pipeline benutzen", im Render Pass |
| `SDL_ReleaseGPUGraphicsPipeline(dev, p)` | | Destruktor |

**`SDL_GPUShaderCreateInfo`**: `code` + `code_size` (die `.spv`-Bytes), `entrypoint = "main"`, `format = SPIRV`, `stage` (`VERTEX` oder `FRAGMENT`), `num_uniform_buffers` (so viele `uniform` im Shader), später `num_samplers` (so viele Texturen im Shader).

**`SDL_GPUGraphicsPipelineCreateInfo`**

| Feld | Bedeutung |
|---|---|
| `vertex_shader`, `fragment_shader` | die zwei Shader |
| `primitive_type` | `TRIANGLELIST` = je 3 Punkte ein Dreieck |
| `target_info.color_target_descriptions` + `num_color_targets` | Format des Bildes (`SDL_GetGPUSwapchainTextureFormat(dev, win)`) |
| `vertex_input_state` | wie ein Vertex im Buffer aussieht (siehe 6) |
| `rasterizer_state.cull_mode` / `front_face` | Rückseiten weglassen / was "vorne" ist (`COUNTER_CLOCKWISE`) |
| `depth_stencil_state` + `target_info.has_depth_stencil_target` + `depth_stencil_format` | Depth Test (siehe 8) |

## 6. Mesh: Vertex Buffer und Index Buffer ✅  (`mesh.cpp`)

Weg der Daten: C++ `vector` → **Transfer Buffer** (CPU darf schreiben) → **GPU Buffer** (GPU liest schnell).

| Befehl | Variablen | Warum / was |
|---|---|---|
| `SDL_CreateGPUBuffer(dev, &info)` | `usage` = `SDL_GPU_BUFFERUSAGE_VERTEX` oder `INDEX`, `size` in Bytes | Speicher auf der GPU |
| `SDL_CreateGPUTransferBuffer(dev, &info)` | `usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD`, `size` | Zwischenstation für die CPU |
| `SDL_MapGPUTransferBuffer(dev, tb, false)` | gibt `void*` | "gib mir einen Pointer zum Reinschreiben" |
| `SDL_memcpy(ziel, quelle, bytes)` | | Daten reinkopieren |
| `SDL_UnmapGPUTransferBuffer(dev, tb)` | | Pointer wieder abgeben |
| `SDL_BeginGPUCopyPass(cmd)` / `SDL_EndGPUCopyPass(cp)` | | Block für Kopierbefehle |
| `SDL_UploadToGPUBuffer(cp, &src, &dst, false)` | `src` = `{tb, offset}`, `dst` = `{buffer, offset, size}` | kopiert vom Transfer Buffer in den GPU Buffer |
| `SDL_ReleaseGPUTransferBuffer(dev, tb)` | | nach dem Upload sofort weg |
| `SDL_BindGPUVertexBuffers(pass, slot, &binding, 1)` | `binding` = `{buffer, offset}` | welche Ecken benutzt werden |
| `SDL_BindGPUIndexBuffer(pass, &binding, SDL_GPU_INDEXELEMENTSIZE_16BIT)` | 16BIT passt zu `Uint16` | welche Ecken zu Dreiecken gehören |
| `SDL_DrawGPUIndexedPrimitives(pass, indexCount, instances, firstIndex, vertexOffset, firstInstance)` | `indexCount` = Anzahl Indices (Würfel: 36), `instances` = 1 | zeichnet. Ohne Index Buffer: `SDL_DrawGPUPrimitives(pass, vertexCount, instances, firstVertex, firstInstance)`. |
| `SDL_ReleaseGPUBuffer(dev, buffer)` | | Destruktor |

**Vertex-Beschreibung in der Pipeline** (muss zum `struct Vertex` und zu den `layout(location=..)` im Shader passen)

| Feld | Bedeutung |
|---|---|
| `SDL_GPUVertexBufferDescription`: `slot`, `pitch = sizeof(Vertex)`, `input_rate = VERTEX` | so groß ist eine Ecke |
| `SDL_GPUVertexAttribute`: `{location, slot, format, offset}` | `location` = Port im Shader, `format` z. B. `FLOAT3`, `offset = offsetof(Vertex, x)` = wo im Struct |

## 7. Matrizen und Uniforms ✅  (`matrix.cpp`, `gpu.cpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `glm::rotate(m, winkel, achse)` | `winkel` in Radiant, `achse` z. B. `(0,1,0)` | Drehung |
| `glm::translate(m, vec3)` | | Verschiebung |
| `glm::scale(m, vec3)` | | Größe |
| `glm::lookAt(pos, ziel, oben)` | Kamera-Position, Blickziel, `(0,1,0)` | **View** |
| `glm::perspective(fov, aspect, nah, fern)` | `fov` = `glm::radians(60.0f)`, `aspect` = `w / h` | **Projection** |
| `proj * view * model` | Reihenfolge wichtig | ergibt `mvp` |
| `SDL_PushGPUVertexUniformData(cmd, slot, ptr, bytes)` | `slot` = `binding` im Shader, `ptr` = `glm::value_ptr(mvp)` | schickt Daten an den Vertex Shader. Gilt für alle folgenden Draws, **pro Objekt neu schicken**. |
| `SDL_PushGPUFragmentUniformData(...)` | wie oben | dasselbe für den Fragment Shader |

Shader: `layout(set = 1, binding = 0) uniform Camera { mat4 mvp; };` (bei SDL_GPU Vertex-Uniforms: `set = 1`).
`GLM_FORCE_DEPTH_ZERO_TO_ONE` muss definiert sein (Tiefe 0..1 wie bei Vulkan). Steht in der `CMakeLists.txt`.

## 8. Depth Buffer ✅  (`gpu.cpp`)

| Befehl / Feld | Variablen | Warum / was |
|---|---|---|
| `SDL_GPUTextureSupportsFormat(dev, format, type, usage)` | `D32_FLOAT`, `TEXTURETYPE_2D`, `DEPTH_STENCIL_TARGET` | gibt es das Format? Sonst `D24_UNORM`. |
| `SDL_CreateGPUTexture(dev, &info)` | `usage = DEPTH_STENCIL_TARGET`, `width`/`height` = Größe des Bildes, `layer_count_or_depth = 1`, `num_levels = 1` | der Depth Buffer: ein Tiefenwert pro Pixel |
| `SDL_ReleaseGPUTexture(dev, tex)` | | Destruktor, und beim Neuanlegen nach Resize |
| `SDL_GPUDepthStencilTargetInfo` | `texture`, `clear_depth = 1.0f` (ganz weit weg), `load_op = CLEAR`, `store_op = DONT_CARE`, `stencil_*` = `DONT_CARE` | wird beim Render Pass als 4. Argument übergeben |
| `depth_stencil_state.enable_depth_test` / `enable_depth_write` | `true` | prüfen und Tiefe merken |
| `depth_stencil_state.compare_op` | `SDL_GPU_COMPAREOP_LESS` | Pixel gewinnt, wenn er näher ist |

Der Depth Buffer muss **so groß wie das Bild** sein, deshalb wird er in `getPic()` neu angelegt, wenn sich die Fenstergröße ändert.

## 8b. Kamera ✅  (`camera.cpp`)

Eine Kamera ist Position + zwei Winkel. Keine SDL-Befehle, nur GLM und Mathe.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `yaw`, `pitch` | Radiant. `yaw` = links/rechts, `pitch` = hoch/runter, beide 0 = Blick Richtung -Z | der ganze Zustand der Drehung |
| `std::sin` / `std::cos` | | machen aus den Winkeln die Blickrichtung `forward()` |
| `glm::cross(a, b)` | `forward()` und `(0,1,0)` | Vektor senkrecht zu beiden: ergibt "rechts" |
| `glm::normalize(v)` | | Länge auf 1 setzen, damit Richtungen gleich schnell sind |
| `glm::length(v)` | | Länge eines Vektors (für Diagonal-Bewegung: durch die Länge teilen) |
| `std::clamp(wert, min, max)` | `pitch`, ±89° (`glm::radians(89.0f)`) | Blick nicht über Kopf, sonst gibt es kein "rechts" mehr |
| `pos += richtung * speed * dt` | `speed` in Einheiten/Sekunde, `dt` = Sekunden | Bewegung unabhängig von der Framerate |
| `glm::lookAt(pos, pos + forward, oben)` | | die View-Matrix |
| `glm::perspective(radians(fov), aspect, nah, fern)` | | die Projection-Matrix |

Vorzeichen: Maus nach rechts (`dx > 0`) = `yaw` größer, Maus nach oben (`dy < 0`) = `pitch` größer, deshalb `pitch -= dy * sens`.

## 9. Texturen ✅  (`texture.cpp`)

Weg der Pixel: Datei → `SDL_LoadFile` → `stbi_load_from_memory` → Transfer Buffer → GPU-Textur.

| Befehl | Variablen | Warum / was |
|---|---|---|
| `stbi_load_from_memory(daten, größe, &w, &h, &n, 4)` | `w`, `h` = Bildgröße, `n` = Kanäle im Original, `4` = immer RGBA ausgeben | entpackt PNG/JPG in rohe Pixel (`Uint8*`, 4 Bytes pro Pixel). Danach `stbi_image_free(ptr)`. |
| `stbi_failure_reason()` | gibt Text | warum das Laden fehlschlug |
| `SDL_CreateGPUTexture(dev, &info)` | `type = SDL_GPU_TEXTURETYPE_2D`, `format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM`, `usage = SDL_GPU_TEXTUREUSAGE_SAMPLER`, `width`, `height`, `layer_count_or_depth = 1`, `num_levels = 1` | die Textur auf der GPU. `num_levels` = Mipmap-Stufen (1 = keine). |
| `SDL_GPUTextureTransferInfo` | `transfer_buffer`, `offset`, `pixels_per_row = w`, `rows_per_layer = h` | **woher** im Transfer Buffer die Pixel kommen |
| `SDL_GPUTextureRegion` | `texture`, `mip_level`, `layer`, `x`, `y`, `z` (Start), `w`, `h`, `d = 1` | **wohin** in der Textur (hier: das ganze Bild) |
| `SDL_UploadToGPUTexture(copy, &src, &dst, false)` | | kopiert vom Transfer Buffer in die Textur, im Copy Pass (wie bei Buffern) |
| `SDL_CreateGPUSampler(dev, &info)` | siehe unten | **wie** die Textur gelesen wird |
| `SDL_BindGPUFragmentSamplers(pass, slot, &binding, 1)` | `binding` = `{texture, sampler}`, `slot` = `binding` im Shader | hängt die Textur an den Fragment Shader, vor dem Draw |
| `SDL_ReleaseGPUSampler(dev, s)` / `SDL_ReleaseGPUTexture(dev, t)` | | Destruktor, **vor** `SDL_DestroyGPUDevice` |

**`SDL_GPUSamplerCreateInfo`**

| Feld | Wert | Bedeutung |
|---|---|---|
| `min_filter` / `mag_filter` | `SDL_GPU_FILTER_NEAREST` oder `LINEAR` | NEAREST = harte Pixel (Pixel-Look), LINEAR = weich gemischt |
| `mipmap_mode` | `SDL_GPU_SAMPLERMIPMAPMODE_NEAREST` | nur relevant mit Mipmaps |
| `address_mode_u/v/w` | `REPEAT` oder `CLAMP_TO_EDGE` | was passiert bei u/v außerhalb 0..1: wiederholen oder Rand festhalten |

**Im Vertex und Shader**

- `struct Vertex { x, y, z, r, g, b, u, v }`: `u, v` = Stelle im Bild. `0,0` = oben links, `1,1` = unten rechts. `r, g, b` ist jetzt eine **Tönung** (weiß = Bild unverändert).
- Pipeline: dritter Eintrag in `SDL_GPUVertexAttribute`: `{2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, u)}`.
- Shader laden: `info.num_samplers = 1` beim Fragment Shader.
- Shader: `layout(set = 2, binding = 0) uniform sampler2D tex;` und `texture(tex, uv)` (der Sampler-Teil heißt im Shader `texture`, im C++ gibt es `SDL_GPUTexture` und `SDL_GPUSampler` getrennt).
- Gpu hat eine **weiße 1×1-Textur** als Ersatz, damit Objekte ohne Textur weiter funktionieren.

**Reihenfolge beim Aufräumen:** Texturen müssen vor dem Device weg. Deshalb `Texture` nach `Gpu` anlegen (wird rückwärts zerstört), und `Gpu` ruft für ihre eigene Textur `white.destroy()` vor `SDL_DestroyGPUDevice` auf.

## 9b. Transform, Object, Formen ✅  (`transform.hpp`, `object.hpp`, `shapes.cpp`)

Keine neuen SDL-Befehle, das ist Ordnung auf deiner Seite. Ziel: ein Ding in der Welt einmal beschreiben und mit einer Zeile zeichnen.

| Teil | Variablen | Warum / was |
|---|---|---|
| `struct Transform` | `pos` (vec3), `rot` (vec3, Radiant um X, Y, Z), `scale` (vec3, 1 = Originalgröße) | Position, Drehung, Größe eines Dings. Nur Zahlen, nichts auf der GPU. |
| `Transform::matrix()` | gibt `glm::mat4` | baut die Model-Matrix: `translate * rotY * rotX * rotZ * scale`. Von rechts gelesen: erst skalieren, dann drehen, dann verschieben. |
| `glm::translate(m, v)` / `glm::rotate(m, winkel, achse)` / `glm::scale(m, v)` | `m` = Matrix, auf die es draufgesetzt wird | die drei Bausteine. Die Reihenfolge der Aufrufe ändert das Ergebnis. |
| `glm::half_pi<float>()` | aus `glm/gtc/constants.hpp` | 90 Grad in Radiant (π/2). Auch `glm::pi<float>()`. |
| `struct Object` | `mesh` (`const Mesh*`), `texture` (`const Texture*`, `nullptr` = keine), `transform` | Form + Bild + Position. **Zeigt nur** auf Mesh und Textur, besitzt sie nicht. |
| `Gpu::draw(obj, viewProj)` | `viewProj = proj * view` einmal pro Frame | baut `viewProj * obj.transform.matrix()` selbst, nimmt bei `texture == nullptr` die weiße Ersatztextur |
| `struct MeshData` | `vertices` (`vector<Vertex>`), `indices` (`vector<Uint16>`) | Rohdaten einer Form, noch nicht auf der GPU |
| `Mesh::create(dev, meshData)` | | lädt die Rohdaten auf die GPU (wie `create(dev, vertices, indices)`) |
| `cubeData()` | | Würfel 1×1×1, Mitte im Ursprung, Farbe weiß, Bild auf jeder Seite |
| `quadData(uvRepeat)` | `uvRepeat` = wie oft das Bild wiederholt wird | Fläche 1×1 in der XY-Ebene, Vorderseite zeigt nach +Z. Boden: `rot.x = -half_pi`, `scale = (breite, tiefe, 1)` |

**Lebensdauer:** `Mesh` und `Texture` müssen **länger leben** als alle `Object`s, die auf sie zeigen, und werden **vor** der `Gpu` zerstört. Deshalb in `main` die Reihenfolge: `Window` → `Gpu` → `Mesh`/`Texture` → `Objects`.

**Ein Objekt ändern:** einfach den Wert setzen, z. B. `world[id].transform.rot.y += dt;`. Die Matrix wird jeden Frame neu gebaut.

**Shader umbenannt:** `tri.vert` / `tri.frag` heißen jetzt `basic.vert` / `basic.frag` (in `shaders/`, in `CMakeLists.txt` und in `gpu.cpp`).

## 10. Modelle laden ✅  (`assets/model.cpp`, `texture.cpp`, `tools/make_test_glb.py`)

**Idee:** Eine `.glb`-Datei ist ein Paket: Meshes, Nodes (Position/Drehung/Größe, verschachtelt), Material, Bild. `Model::load` liest alles, rechnet die Node-Positionen in die Vertices ein und baut daraus **ein** `Mesh` (+ optional eine `Texture`). Danach benutzt du das Modell wie jedes andere Mesh: `Object` zeigt drauf.

### Die Klasse `Model` (`model.hpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Model m;` | `meshObj` (Mesh), `texObj` (Texture), `hasTexture` | besitzt die GPU-Daten, nicht kopierbar. **In main nach `Gpu` anlegen**, damit es vor dem Device stirbt |
| `m.load(dev, "assets/figur.glb", smooth)` | `dev` = `gpu.getDevice()`, Pfad ab dem Ordner der .exe, `smooth` false = Pixel-Look | lädt Datei, gibt `false` + Log-Meldung bei Fehler |
| `m.mesh()` | gibt `const Mesh*` | für `Object::mesh` |
| `m.texture()` | gibt `const Texture*` oder `nullptr` | für `Object::texture`. nullptr = Modell hat keine Textur -> weiße Textur, nur Vertex-Farbe |

### Was in `Model::load` passiert (cgltf)

| Schritt | Befehl | Variablen | Warum / was |
|---|---|---|---|
| 1 | `cgltf_parse_file(&opt, path, &data)` | `opt` = `cgltf_options{}`, `data` = `cgltf_data*` | liest den JSON-Teil. Geht für `.glb` und `.gltf` |
| 2 | `cgltf_load_buffers(&opt, data, path)` | | lädt die Binärdaten (bei .glb schon in der Datei, bei .gltf die `.bin`) |
| 2 | `cgltf_validate(data)` | | prüft, ob Indices/Accessors nicht ins Leere zeigen |
| 3 | `data->nodes[n].mesh` | `data->nodes_count` | wir gehen **alle Nodes** durch, die ein Mesh tragen (Meshes selbst haben keine Position, die steckt im Node) |
| 3 | `cgltf_node_transform_world(&node, m)` | `m` = `float[16]` | Matrix des Nodes **inklusive aller Eltern**. Spaltenweise wie glm |
| 3 | `glm::make_mat4(m)` | | float[16] -> `glm::mat4` |
| 3 | `node.mesh->primitives[p]` | `.type`, `.attributes`, `.indices`, `.material` | Primitive = Stück Mesh mit einem Material. Nur `cgltf_primitive_type_triangles` |
| 3 | `attributes[i].type` | `position` / `texcoord` / `color`, `.index`, `.data` (Accessor) | passende Datenströme heraussuchen. POSITION Pflicht, UV und Farbe optional (UV 0,0 / Farbe weiß) |
| 3 | `cgltf_accessor_read_float(acc, i, out, n)` | `i` = Vertex-Nr., `out` = float-Array, `n` = Anzahl floats | liest Wert Nr. i, egal in welchem Format (auch normalisierte Bytes/Shorts) |
| 3 | `cgltf_accessor_read_index(prim.indices, i)` | | liest Index Nr. i (Byte/Short/Int). Ohne `indices`: 0,1,2,... |
| 3 | `world * vec4(p, 1)` | | Punkt an seinen Platz im Modell schieben (Node-Matrix einrechnen) |
| 3 | `base = out.vertices.size()` | | Offset: Indices jeder Primitive zeigen auf ihre **eigenen** Vertices, nach dem Zusammenfügen müssen sie um `base` verschoben werden |
| 4 | `material.pbr_metallic_roughness.base_color_texture.texture->image` | | erstes Material mit Basisfarben-Textur |
| 4 | `image->buffer_view` | `buffer->data + offset`, `size` | Bild steckt in der Datei (typisch .glb) -> `Texture::loadFromMemory` |
| 4 | `image->uri` | `cgltf_decode_uri` | Bild liegt als eigene Datei neben dem Modell -> `Texture::load` mit Pfad relativ zum Modell. `data:`-URIs werden nicht unterstützt |
| 5 | `cgltf_free(data)` | | alles ist jetzt kopiert, freigeben |
| 5 | `meshObj.create(dev, md)` | `md` = `MeshData` | auf die GPU hochladen |

### Neu in `Texture`

| Befehl | Variablen | Warum / was |
|---|---|---|
| `tex.loadFromMemory(dev, data, size, smooth)` | `data`/`size` = die **komprimierten** PNG/JPG-Bytes im Speicher | wie `load`, nur ohne Datei. `load` ruft jetzt intern diese Funktion auf |

### Regeln und Grenzen

- **Koordinaten:** glTF ist rechtshändig, Y oben, Vorderseiten gegen den Uhrzeigersinn, UV 0,0 = oben links. Das ist genau wie in der Engine, es wird **nichts** umgedreht.
- **Max. 65535 Vertices** pro Modell (Mesh nutzt `Uint16`). Sonst Log-Meldung und `load` gibt false.
- **Noch nicht unterstützt:** Normalen/Licht, Animation, Skelette, mehrere Texturen/Materialien pro Modell (alles wird zu einem Mesh mit der ersten Textur), Base-Color-Faktor. Angezeigt wird `Textur * Vertex-Farbe`.
- Ein Mesh, viele Objects: `o.mesh = model.mesh();` für beliebig viele Objects, nichts wird kopiert.

### Blender-Export (für dein eigenes Modell)

`File > Export > glTF 2.0 (.glb/.gltf)`: Format **glTF Binary (.glb)**, Transform **+Y Up** an, Mesh: **Apply Modifiers** an, **Vertex Color** an (wenn du Farben nutzt), Material: **Export**. Im Material muss die Textur an **Base Color** des Principled BSDF hängen, dann wird sie eingebettet. Dreiecke werden automatisch erzeugt. Datei in `assets/` legen, dann `modeldemo.exe assets/deinmodell.glb`.

### Testmodell

`python tools/make_test_glb.py` (braucht `pip install pillow`) schreibt `assets/figur.glb`: Figur aus 7 Quadern mit eingebetteter Mauer-Textur, je Teil eigene Vertex-Farbe, Kopf als Kind des Körpers (testet verschachtelte Nodes), Arme/Beine teilen sich ein Mesh.

### Example

`examples/modeldemo.cpp`: 5 Figuren auf dem Boden, mittlere dreht sich. Steuerung wie `camdemo`. Optional: Pfad als erstes Argument.

## 11. 2D-Zeichnen ✅  (`draw2d.cpp`, `shaders/ui.*`, `gpu.cpp`)

**Idee:** `Draw2D` sammelt pro Frame Rechtecke, Bilder und Text in Pixel-Koordinaten (0,0 = oben links, y nach **unten**) und zeichnet sie am Ende über das 3D-Bild. Eigene Pipeline: **ohne Depth Test**, **mit Blending** (Durchsichtigkeit), Matrix `glm::ortho`.

### Ablauf pro Frame (Reihenfolge wichtig)

```
ui.begin(w, h);                    // neue Liste (w, h = SDL_GetWindowSizeInPixels)
ui.rect(...); ui.text(...);        // nur SAMMELN
gpu.colcoms(); gpu.getPic();
ui.upload(gpu);                    // VOR beginPass: Copy Pass geht nicht in einem Render Pass
gpu.beginPass(...); 3D zeichnen;
ui.draw(gpu);                      // ZULETZT im Pass: 2D liegt oben
gpu.endPass(); gpu.subGpu();
```

### Die Klasse `Draw2D` (`draw2d.hpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Draw2D ui; ui.create(gpu)` | | einmal am Anfang: Pipeline, Buffer, weiße Textur. **In main nach `Gpu` anlegen** |
| `ui.begin(w, h)` | `w`, `h` = Fenstergröße in Pixeln | leert die Liste, baut `proj = glm::ortho(0, w, h, 0, -1, 1)` (oben = 0) |
| `ui.rect(x, y, w, h, color)` | `color` = `vec4(r,g,b,a)` 0..1, a = Deckkraft | gefülltes Rechteck, x/y = linke obere Ecke |
| `ui.rectOutline(x, y, w, h, thick, color)` | `thick` = Dicke in Pixeln | nur der Rand (4 schmale Rechtecke) |
| `ui.image(tex, x, y, w, h, tint)` | `tex` = `Texture`, `tint` = Farbe, mit der multipliziert wird (weiß = unverändert) | ganzes Bild als Sprite |
| `ui.imageRegion(tex, x, y, w, h, u0, v0, u1, v1, tint)` | `u0,v0` = obere linke, `u1,v1` = untere rechte Ecke im Bild (0..1) | Ausschnitt, z.B. aus einem Sprite Sheet |
| `ui.text(x, y, str, color, scale)` | `scale` = Vergrößerung (2 = gut lesbar), `\n` = neue Zeile | Text. **Nur ASCII** (32..126), alles andere wird `?` (also kein ä/ö/ü/ß: `ae`, `oe` ... schreiben) |
| `ui.textWidth(str, scale)`, `ui.textHeight(str, scale)` | | Größe in Pixeln, z.B. zum Zentrieren |
| `ui.upload(gpu)` | | Ecken in den Vertex Buffer kopieren (Transfer Buffer + Copy Pass, `cycle = true`) |
| `ui.draw(gpu)` | | Pipeline binden, `proj` als Uniform, pro Draw Call: Textur binden + `SDL_DrawGPUIndexedPrimitives` |

### Wie es innen funktioniert (`draw2d.cpp`)

| Teil | Variablen | Warum / was |
|---|---|---|
| `struct Vertex2D` | `x,y` (Pixel), `u,v`, `r,g,b,a` | eine Ecke. Farbe hat Alpha, deshalb vec4 |
| `quad(tex, x, y, w, h, u0, v0, u1, v1, color)` | `verts` (Ecken), `batches` (Draw Calls) | jedes Rechteck = 4 Ecken. Alles andere (rect, image, Text) ruft diese Funktion |
| `Batch` | `tex`, `firstIndex`, `indexCount` | gleiche Textur hintereinander = **ein** Draw Call. Wechselt die Textur, beginnt ein neuer |
| Index Buffer | `MAX_QUADS = 8192` | fest, einmal gefüllt: `0,1,2, 2,3,0, 4,5,6 ...`. Ecken: 0 oben links, 1 oben rechts, 2 unten rechts, 3 unten links |
| Vertex Buffer + Transfer Buffer | | jeden Frame neu gefüllt (dynamisch). Mehr als 8192 Rechtecke pro Frame: Log-Meldung, Rest wird nicht gezeichnet |
| `white` | 1x1 weiße `Texture` | Rechtecke und Text benutzen sie, dann zählt nur die Farbe |
| Blending in `color_target_descriptions[0].blend_state` | `enable_blend = true`, `src_color_blendfactor = SRC_ALPHA`, `dst_color_blendfactor = ONE_MINUS_SRC_ALPHA`, `color_blend_op = ADD` | neu = Quelle * Alpha + Hintergrund * (1 - Alpha) |
| `has_depth_stencil_target = true`, `depth_stencil_format = gpu.getDepthFormat()` | Test und Schreiben aus | der Render Pass hat einen Depth Buffer, die Pipeline muss dasselbe Format angeben, benutzt ihn aber nicht |
| `cull_mode = NONE` | | 2D hat keine Rückseite |
| Text | `stb_easy_font_print` | liefert Rechtecke (Striche der Buchstaben), wir wandeln sie in `rect()`-Aufrufe um und skalieren. `cleanText` ersetzt Fremdzeichen, sonst Absturz im stb-Array |
| Shader `ui.vert` / `ui.frag` | Uniform `Ortho { mat4 proj; }` (set 1), Sampler (set 2) | `gl_Position = proj * vec4(pos, 0, 1)`, Ausgabe `texture(tex, uv) * color` |

### Neu in `Gpu`

| Befehl | Warum / was |
|---|---|
| `loadShader(device, file, stage, uniforms, samplers)` | war `static` in gpu.cpp, ist jetzt frei benutzbar (Draw2D braucht es auch) |
| `getCmd()`, `getPass()` | Command Buffer / Render Pass, für Klassen die selbst in den Frame zeichnen |
| `getDepthFormat()`, `getColorFormat()` | damit andere Pipelines zum Render Pass passen |

### Neu in `Input`

| Befehl | Warum / was |
|---|---|
| `input.mousePosX()`, `input.mousePosY()` | Mausposition im Fenster in Pixeln (0,0 = oben links). Nicht `mouseX()`: das ist nur die Bewegung dieses Frames |

### Grenzen

- Keine eigene Schrift/TTF (kommt später mit stb_truetype), die eingebaute Schrift ist klein und eckig.
- Kein Clipping (Scissor), also keine scrollbaren Bereiche.
- Pixel = Fensterpixel. Bei Windows-Skalierung (HiDPI) können Maus (Fensterkoordinaten) und Bild (Pixel) abweichen.
- 2D wird nach dem 3D im selben Pass gezeichnet. Wer danach wieder 3D zeichnen will, muss `basic`-Pipeline neu binden (macht `beginPass`).

---

## 11b. GUI ✅  (`gamelib/gui.cpp`) – gehört zur **gamelib**, nicht zur Engine

**Idee:** Immediate-Mode-GUI. Keine Objekte speichern: du rufst jeden Frame die Widgets auf, sie malen sich über `Draw2D` und sagen sofort, ob geklickt wurde. Das GUI kennt nur Zahlen (Mausposition, Taste), nicht `Input`/SDL.

```cpp
Gui gui(ui);                                           // einmal, ui = Draw2D
gui.begin(input.mousePosX(), input.mousePosY(), input.mouseDown(SDL_BUTTON_LEFT));   // jeden Frame zuerst
gui.panel("Titel", 20, 20, 280, 360);                  // Fenster, Widgets darunter stehen untereinander
gui.label("Text");
if (gui.button("Los")) { ... }                         // true im Klick-Frame
gui.checkbox("An", an);                                // an = bool-Variable
gui.slider("Tempo", tempo, 0.0f, 5.0f);                // tempo = float-Variable
```

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Gui gui(ui)` | `draw` = Referenz auf `Draw2D` | malt über ui. `ui` muss länger leben als `gui` |
| `gui.begin(mx, my, down)` | `mx,my` = Maus in Pixeln, `down` = linke Taste | pro Frame vor allen Widgets. Merkt `prevDown`, setzt `idCounter = 0`, `overGui = false` |
| `gui.panel(title, x, y, w, h)` | `px,py,pw` = Panel, `cy` = nächste freie Zeile | Hintergrund (durchsichtig), Titelleiste, Rand. Danach beginnen die Zeilen |
| `gui.label(text)` | | Text in einer Zeile |
| `gui.button(text)` | `id`, `active`, `hover` | **Klick** = Taste geht auf dem Button runter (`active = id`) und wird auf ihm wieder losgelassen. Gibt true im Loslass-Frame |
| `gui.checkbox(text, value)` | `value` = deine bool-Variable | schaltet `value` um, gibt true wenn geändert |
| `gui.slider(text, value, minV, maxV)` | `value` = deine float-Variable | solange festgehalten: Maus-x -> 0..1 -> Wertebereich. true wenn geändert |
| `gui.space(px)` | | Abstand |
| `gui.mouseOver()` | `overGui` | true, wenn die Maus über einem Panel ist (z.B. damit das Spiel dann nicht schießt). Gilt nach `panel()` |

**Regeln:**
- Widgets **jeden Frame in derselben Reihenfolge** aufrufen (die Nummer `id` kommt aus der Reihenfolge).
- Farben und Maße stehen oben in `gui.cpp` und `gui.hpp` (`PAD`, `ROW`, `GAP`, `C_BTN` ...), dort änderst du den Look.
- Sehr kurze Klicks (kürzer als ein Frame) können verloren gehen, weil der Mausstand einmal pro Frame gelesen wird. Bei normalem Klicken kein Problem.
- Die Maus muss frei sein (nicht von der Kamera gefangen), sonst bekommt das GUI `down = false`.

### Example `examples/guidemo.cpp`

3D-Szene (Figuren) mit einem Einstellungs-Panel: FPS, Checkbox (Figuren drehen), Slider (Tempo, FOV), Checkbox (Fadenkreuz), Button (Kamera zurück), Button (Beenden). Dazu HUD-Text, zwei Sprites oben rechts (`image` und `imageRegion` mit Alpha) und ein Fadenkreuz. **TAB** = Maus fangen/freigeben, Kamera wie in `camdemo`.

## 12. Audio ✅  (`audio/sound.cpp`, `audio/audio.cpp`, `audio/vorbis_impl.c`)

**Idee:** `Sound` = ein fertig entpackter Klang im RAM (nur Daten). `Audio` = spielt Sounds ab und mischt beliebig viele gleichzeitig ("Stimmen"). Dazu nutzt jede Stimme einen eigenen `SDL_AudioStream`, alle sind an **ein** Audio-Gerät gebunden, SDL mischt sie. Es gibt keinen eigenen Audio-Thread und keine Callbacks: du rufst nur jeden Frame `audio.update()`.

### Die Klasse `Sound` (`sound.hpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Sound s;` | `spec` (Format), `data` (Samples), `length` (Bytes) | nicht kopierbar. **Vor `Audio` anlegen**, dann stirbt Audio zuerst und kein Sound wird freigegeben, während er läuft |
| `s.load("assets/beep.wav")` | Pfad ab dem Ordner der .exe | die **Endung** entscheidet: `.wav` oder `.ogg`. Gibt false + Log bei Fehler (Datei fehlt, falsches Format) |
| `s.duration()` | | Länge in Sekunden |
| `s.valid()`, `s.format()`, `s.bytes()`, `s.size()` | | für Audio (Rohdaten und Format) |

Intern: `.wav` -> `SDL_LoadWAV(path, &spec, &data, &length)` (SDL liest alle gängigen WAV-Formate). `.ogg` -> `SDL_LoadFile` + `stb_vorbis_decode_memory` (liefert 16-Bit-Samples, `short*`), dann in SDL-Speicher kopiert, damit alles mit `SDL_free` freigegeben wird. Die ganze Datei wird entpackt: 3 Minuten Musik ≈ 30 MB.

### Die Klasse `Audio` (`audio.hpp`)

| Befehl | Variablen | Warum / was |
|---|---|---|
| `Audio audio; audio.start()` | `device`, `deviceSpec` | `SDL_InitSubSystem(SDL_INIT_AUDIO)`, dann `SDL_OpenAudioDevice(DEFAULT_PLAYBACK, 48000 Hz, 2 Kanäle, F32)`. Gibt false ohne Audio-Gerät, dann tun alle Funktionen nichts (das Spiel läuft ohne Ton weiter) |
| `audio.update()` | | **jeden Frame**: fertige Effekte aufräumen, Schleifen nachfüllen. Ohne `update()` bleiben Stimmen hängen |
| `audio.play(sound, volume, pitch, loop)` | `volume` 0..1 (1 = normal), `pitch` 1 = normal, 2 = doppelt so schnell und eine Oktave höher, `loop` = Endlosschleife | Effekt starten. Gibt eine **ID** zurück (zum Stoppen/Ändern) oder **0**, wenn es nicht ging (kein Gerät, mehr als 32 Stimmen) |
| `audio.playMusic(sound, volume)` | | Musik: Endlosschleife, Gruppe MUSIC, **immer nur eine** (neue ersetzt die alte) |
| `audio.stop(id)`, `stopMusic()`, `stopAll()` | | beenden. Unbekannte ID: nichts passiert |
| `audio.isPlaying(id)`, `isMusicPlaying()` | | läuft die Stimme noch? (ID 0 = nein) |
| `audio.setVolume(id, v)`, `setPitch(id, p)` | `p` 0.01 .. 100 | eine laufende Stimme ändern |
| `audio.setMasterVolume(v)`, `setSfxVolume(v)`, `setMusicVolume(v)` | `master`, `groupVol[SFX/MUSIC]` | Lautstärke = Sound * Gruppe * Master. 0 = stumm, 1 = unverändert, >1 lauter (kann übersteuern) |
| `audio.activeVoices()`, `isRunning()` | | Anzahl laufender Stimmen / Gerät offen |
| `audio.shutdown()` | | alles beenden (macht auch der Destruktor). Mehrfach aufrufen ist harmlos |

### Wie es innen funktioniert (`audio.cpp`)

| Teil | Befehl | Warum / was |
|---|---|---|
| Stimme anlegen | `SDL_CreateAudioStream(&sound.format(), &deviceSpec)` | Stream nimmt Daten im Format des Sounds und gibt sie im Format des Geräts ab (rechnet Abtastrate, Kanäle, Bit-Tiefe um) |
| ans Gerät binden | `SDL_BindAudioStream(device, stream)` | ab hier holt das Gerät die Daten und **mischt alle gebundenen Streams** zusammen |
| Lautstärke | `SDL_SetAudioStreamGain(stream, volume * groupVol)` | pro Stimme. Master: `SDL_SetAudioDeviceGain(device, master)` |
| Tonhöhe | `SDL_SetAudioStreamFrequencyRatio(stream, pitch)` | Tempo und Tonhöhe ändern sich zusammen (wie eine schneller laufende Schallplatte) |
| Effekt | `SDL_PutAudioStreamData(...)` + `SDL_FlushAudioStream(stream)` | alles einmal einlegen. Flush = "Ende der Daten", der Rest wird noch umgerechnet |
| Effekt fertig? | `SDL_GetAudioStreamQueued(...) == 0 && SDL_GetAudioStreamAvailable(...) == 0` | nichts mehr in der Warteschlange und nichts mehr umgerechnet bereit -> `SDL_DestroyAudioStream` (löst den Stream auch vom Gerät) |
| Schleife | `fillLoop`: legt den Sound wieder ein, solange weniger als `LOOP_AHEAD` = 3 s bereitliegen | so ist die Schleife **lückenlos** und bleibt es auch, wenn das Spiel kurz hängt (z.B. Fenster wird verschoben) |
| Limit | `MAX_VOICES = 32` | darüber: Log (einmal) und `play` gibt 0 zurück |
| ID | `nextId`, `Voice{id, stream, sound, loop, volume, group}` | IDs werden nie wiederverwendet, 0 = ungültig |

### Regeln und Grenzen

- **Reihenfolge in main:** `Window` ... `Sound` ... `Audio`. Audio muss vor `Window` sterben (`SDL_Quit`), Sounds nach Audio.
- Ein `Sound` darf nicht freigegeben werden, solange er läuft (`stop` oder die Reihenfolge oben).
- Kein 3D-Ton/Panning, keine Effekte (Hall usw.), Musik wird nicht gestreamt sondern ganz im RAM gehalten. Das kommt bei Bedarf später.
- `.ogg` ist ein Kompromiss aus Dateigröße und Qualität (Musik), `.wav` ist größer, lädt dafür ohne Entpacken (kurze Effekte).
- Zufallszahl für die Tonhöhe im Demo: `SDL_randf()` (0..1).

### Testdaten

`python tools/make_test_audio.py` (braucht `pip install numpy`, `ffmpeg` optional) schreibt in `assets/`: `beep.wav` (44100 Hz mono), `click.wav` (22050 Hz mono, testet die Umrechnung), `music.wav` (8 s Stereo-Arpeggio, nahtlos) und `music.ogg` (dasselbe als OGG, testet den Loader).

### Example `examples/audiodemo.cpp`

Panel mit Schiebereglern (Master, Effekte, Musik), Buttons und Tasten: **1** Beep, **2** Klick, **3** Beep mit zufälliger Höhe, **M** Musik an/aus, **S** alles stoppen. Zeigt die Zahl der Stimmen. Andere Musikdatei testen: `audiodemo.exe assets/music.wav`.

## 12b. Netzwerk ✅  (`net/net.cpp`, `net/bytes.hpp`)  – optional, mit ENet

**Idee:** Netzwerk über **UDP** mit der Library **ENet** (v1.3.18, per FetchContent). ENet bringt mit: Verbindungsaufbau, Ping, Timeout, Pakete **zuverlässig** (kommen an, richtige Reihenfolge) oder **unzuverlässig** (schnell, dürfen verloren gehen), mehrere Kanäle, große Pakete werden automatisch zerlegt. Die Engine liefert nur den **Transport**. Was synchronisiert wird (Protokoll, Vorhersage, Lobby) macht das Spiel bzw. die gamelib.

Abschaltbar: `cmake -DENGINE_NET=OFF ...` (dann wird ENet nicht geladen, `netdemo` und `net.cpp` fehlen). Mit `ON` ist `ENGINE_NET=1` definiert. Unter Windows linkt ENet `ws2_32` und `winmm` selbst.

### Die Klasse `Net` (`net.hpp`)

Ein `Net`-Objekt ist entweder **Server** oder **Client**. Peer-ID = Nummer einer Verbindung: beim Server hat jeder Client eine (0 .. maxClients-1, wird nach dem Weggehen wiederverwendet), beim Client ist der Server immer `Net::SERVER` (= 0).

| Befehl | Variablen | Warum / was |
|---|---|---|
| `net.startServer(port, maxClients=32, channels=2)` | `port` = UDP-Port (1..65535), `maxClients`, `channels` (1..255) | lauscht auf allen Netzwerkkarten. false (+Log), wenn Port belegt |
| `net.startClient(channels=2)` | | Client-Host mit genau einer Verbindung. Verbindet noch nicht |
| `net.connect(host, port, timeoutMs=7000)` | `host` = IP `"192.168.0.5"` oder Name `"localhost"` | startet den Verbindungsversuch, gibt **sofort** zurück. Ergebnis kommt als `Connected` oder `Disconnected` aus `poll`. Ein Name wird aufgelöst, das kann kurz warten |
| `net.poll(ev)` | `ev` = `NetEvent` | nächstes Ereignis holen, false wenn keins da. **Jeden Frame** als `while (net.poll(ev)) {...}`. Sendet dabei auch alles Gesammelte. Ohne `poll` geht nichts raus |
| `net.send(peer, channel, data, size, reliable=true)` | `reliable` true = sicher und in Reihenfolge (Chat, Anmeldung, Ereignisse), false = schnell, darf verloren gehen, ältere werden übersprungen (Positionen) | false bei ungültiger/nicht verbundener Peer-ID, Kanal ≥ channels, Paket > `MAX_PACKET`, `data == nullptr` mit size > 0 |
| `net.send(peer, channel, writer, reliable)` | `writer` = `ByteWriter` | dasselbe mit einem fertig gebauten Paket |
| `net.broadcast(channel, data, size, reliable)` / `(channel, writer, reliable)` | | dasselbe Paket an **alle** Verbundenen (Server -> alle Clients) |
| `net.disconnect(peer)` | | freundlich beenden, danach kommt `Disconnected` |
| `net.flush()` | | gesammelte Pakete sofort senden, statt erst im nächsten `poll` |
| `net.stop()` | | trennt alle freundlich (wartet höchstens 0,3 s, damit die Gegenseite `Disconnected` bekommt), gibt den Host frei. Macht auch der Destruktor, doppelt aufrufen ist harmlos |
| `isRunning()`, `isServer()`, `isClient()` | `host`, `server` | Zustand |
| `isConnected(peer)`, `connectedCount()` | | aktive Verbindungen |
| `pingMs(peer)` | `roundTripTime` | Umlaufzeit in ms, -1 = keine Verbindung. **Direkt nach dem Verbinden steht 500** (ENets Startwert), bis gemessen wurde |
| `address(peer)` | | `"192.168.0.7:51234"`, leer wenn nicht verbunden |
| `bytesSent()`, `bytesReceived()`, `resetStats()` | `totalSentData`, `totalReceivedData` | Summe seit Start / Reset. Für "Bytes pro Sekunde" die Differenz pro Sekunde bilden (ENet zählt als `Uint32`, bei langer Laufzeit zwischendurch `resetStats()`) |
| Konstanten | `Net::SERVER = 0`, `Net::MAX_PACKET = 64 KiB` | größer als `MAX_PACKET` wird weder gesendet noch empfangen (Schutz gegen Riesenpakete von Fremden) |

### `NetEvent`

| Feld | Inhalt |
|---|---|
| `type` | `Connected` (Server: jemand ist da, Client: Verbindung steht), `Disconnected` (beendet, verloren oder **Verbindungsversuch fehlgeschlagen**), `Received`, `None` |
| `peer` | von wem (Peer-ID) |
| `channel` | Kanal (nur bei `Received`) |
| `data` | Inhalt als `std::vector<Uint8>` (nur bei `Received`), lesen mit `ByteReader` |

### Pakete bauen und lesen: `ByteWriter` / `ByteReader` (`bytes.hpp`)

Warum nicht einfach eine `struct` schicken? Verschiedene Rechner/Compiler legen structs verschieden ab (Ausrichtung, Byte-Reihenfolge). Hier wird jedes Feld einzeln und immer gleich geschrieben (**little endian**).

| Befehl | Warum / was |
|---|---|
| `w.u8(v)`, `w.u16(v)`, `w.u32(v)`, `w.i32(v)`, `w.f32(v)` | schreibt 1/2/4/4/4 Bytes. `f32` schreibt die 32 Bits des floats |
| `w.str(text)` | Länge (u16, max 65535) + Zeichen |
| `w.bytes(ptr, n)` | rohe Bytes anhängen |
| `w.size()`, `w.ptr()`, `w.data()`, `w.clear()` | Inhalt |
| `ByteReader r(ev.data)` (oder `(ptr, size)`) | liest in **derselben Reihenfolge** wie geschrieben |
| `r.u8()`, `u16()`, `u32()`, `i32()`, `f32()`, `str()` | lesen. **Über das Ende hinaus** liefert 0 bzw. leeren Text und setzt `ok()` auf false. Es wird nie außerhalb des Speichers gelesen |
| `r.ok()` | **nach dem Lesen immer prüfen**, bevor man den Werten traut. false = Paket war zu kurz/kaputt -> wegwerfen |
| `r.left()` | noch ungelesene Bytes |

### Typischer Ablauf

```cpp
// Server                                      // Client
Net net;                                       Net net;
net.startServer(7777);                         net.startClient();
                                               net.connect("192.168.0.5", 7777);
// jeden Frame:
NetEvent ev;
while (net.poll(ev)) {
    if (ev.type == NetEvent::Connected)    { /* neuer Spieler ev.peer */ }
    if (ev.type == NetEvent::Disconnected) { /* Spieler weg */ }
    if (ev.type == NetEvent::Received) {
        ByteReader r(ev.data);
        Uint8 type = r.u8();  float x = r.f32();
        if (!r.ok()) continue;                 // kaputtes Paket
        /* Werte pruefen (isfinite, Bereich) bevor man sie benutzt! */
    }
}
ByteWriter w; w.u8(2); w.f32(x);
net.send(Net::SERVER, 1, w, false);            // Client -> Server, schnell
```

### Wie es innen funktioniert (`net.cpp`)

| Teil | ENet-Befehl | Warum / was |
|---|---|---|
| Start | `enet_initialize()` / `enet_deinitialize()` | gelten fürs ganze Programm. Zähler `g_enetUsers`, damit mehrere `Net`-Objekte (z.B. Server+Client im selben Prozess) sich das teilen |
| Server-Host | `enet_host_create(&addr, maxClients, channels, 0, 0)` mit `addr.host = ENET_HOST_ANY` | 0, 0 = Bandbreite unbegrenzt |
| Client-Host | `enet_host_create(nullptr, 1, channels, 0, 0)` | keine feste Adresse, ein Platz |
| Größenlimit | `host->maximumPacketSize = MAX_PACKET`, `maximumWaitingData = 1 MiB` | ENet verwirft größere Pakete |
| Verbinden | `enet_address_set_host` + `enet_host_connect` + `enet_peer_timeout(peer, 0, min, max)` | kurzer Timeout nur für den Verbindungsaufbau, bei `Connected` wieder `enet_peer_timeout(peer, 0, 0, 0)` = ENet-Standard |
| Ereignisse | `enet_host_service(host, &e, 0)` | 0 = nicht warten. Verarbeitet eingehende **und** ausgehende Pakete. `ev.peer = e.peer->incomingPeerID` |
| Empfangen | `e.packet->data/dataLength` kopieren, dann `enet_packet_destroy` | wir geben dir eine Kopie, du musst nichts freigeben |
| Senden | `enet_packet_create(data, size, flags)` + `enet_peer_send` | `ENET_PACKET_FLAG_RELIABLE` oder 0. Bei Fehler Paket selbst zerstören, sonst gehört es ENet |
| Broadcast | `enet_host_broadcast` | ein Paket an alle |
| Trennen | `enet_peer_disconnect`, beim Beenden warten auf Bestätigung | Gegenseite bekommt `Disconnected` |

### Regeln und Grenzen

- **Verbindungs-Timeout:** ENet verdoppelt die Wartezeit je Versuch und prüft nur nach ca. 0,5 / 1,5 / 3,5 / 7,5 / 15,5 s. `Disconnected` kommt beim ersten Zeitpunkt, der nicht kleiner als `timeoutMs` ist (Standard 7000 -> nach ca. 7,5 s). Ein abgestürzter Client wird vom Server nach ENets normalem Timeout (einige Sekunden bis 30 s) erkannt, ein sauber beendeter sofort.
- **Keine Verschlüsselung, keine Anmeldung, keine Cheat-Sicherheit.** Alles, was von außen kommt, ist unvertraut: `ByteReader::ok()` prüfen, Zahlen auf `isfinite` und Bereiche prüfen, Peer-IDs prüfen. Der Server sollte maßgeblich sein.
- **Kanäle sind unabhängig:** ein verlorenes Paket auf Kanal 0 bremst Kanal 1 nicht. Übliche Aufteilung: 0 = zuverlässig, 1 = schnell.
- **Nicht gesendet pro Frame, sondern mit fester Rate** (z.B. 20-30 mal pro Sekunde), sonst wird viel zu viel Verkehr erzeugt.
- **Windows-Firewall:** beim ersten Start eines Servers fragt Windows, ob der Zugriff erlaubt wird. Im Heimnetz "Private Netzwerke" erlauben. Aus dem Internet erreichbar nur mit Port-Weiterleitung (UDP) im Router.
- Peer-IDs werden wiederverwendet: wer weggeht, dessen Daten sofort löschen (`Disconnected` abwarten), sonst erbt der Neue sie.
- IPv6, Verschlüsselung, NAT-Durchdringung, Lobby/Server-Suche gibt es nicht.

### Example `examples/netdemo.cpp`

```
netdemo.exe server [port]                    Server (Standard 7777)
netdemo.exe client [host] [port] [auto]      Client (Standard 127.0.0.1:7777)
```

Jeder Client steuert ein Quadrat mit **WASD** (die Tasten stehen im Example, nicht in der Engine), `auto` lässt es im Kreis laufen. Der Server sammelt alle Positionen und verteilt sie, jeder sieht alle Quadrate. Protokoll: Kanal 0 zuverlässig für die Anmeldung (`WELCOME` mit deiner ID), Kanal 1 unzuverlässig für Positionen (`POS` Client -> Server 30x pro Sekunde, `STATE` Server -> alle 20x pro Sekunde). Fremde Quadrate gleiten weich zur Zielposition. Zum Testen auf einem Rechner: ein Fenster `server`, zwei Fenster `client`. Im LAN: auf dem Client die IP des Servers angeben.

## 13. Skelett-Animation ✅  (`anim/`, `render/skinmesh.*`, `assets/skinmodel.*`, `shaders/skin.vert`, `gpu.cpp`)

**Idee:** Ein Mesh hängt an einem Skelett aus Joints (Knochen-Gelenken). Jede Ecke gehört zu bis zu 4 Joints mit Gewichten (Summe 1). Der **Animator** rechnet pro Frame aus "Clip + Zeit" eine Matrix pro Joint (Bone-Matrix). Der **Skinning-Shader** mischt die 4 Matrizen einer Ecke nach Gewicht und bewegt die Ecke damit.

**Aufteilung (wer was macht):**
| Teil | Datei | Aufgabe | braucht GPU? |
|---|---|---|---|
| Daten | `anim/skeleton.hpp` | `Skeleton`, `Clip`, `Channel`, `AnimData` | nein |
| Rechnen | `anim/animator.hpp/.cpp` | Zeit, Keyframes suchen, Slerp, Bone-Matrizen | nein |
| Laden | `assets/skinmodel.hpp/.cpp` | Skelett, Clips, Mesh, Textur aus glTF | ja (Mesh/Textur) |
| Mesh | `render/skinmesh.hpp/.cpp` | `SkinVertex`, `SkinnedMesh` | ja |
| Zeichnen | `gpu.cpp`, `shaders/skin.vert` | zweite Pipeline, `Gpu::draw(SkinnedObject, viewProj)` | ja |

**Spielzustand / Client (Logik-Trennung):** Die Pose ist eine reine Funktion von (Clip, Zeit, Skelett). Ein Server oder Spielzustand speichert höchstens "Animation X, Zeit T" (`Animator::clip()`, `time()`, per `play()` und `setTime()` wieder setzen). Die Matrizen (`evaluate()`) werden nur im Client berechnet. `Animator::evaluate(skel, clip, t, out)` ist `static` und braucht kein Fenster.

### Daten (`anim/skeleton.hpp`)
| Typ | Variablen | Warum / was |
|---|---|---|
| `JointTRS` | `t` (vec3), `r` (quat, glm: w,x,y,z), `s` (vec3) | Position, Drehung, Größe eines Joints relativ zum Eltern-Joint |
| `Skeleton` | `names`, `parent` (-1 = Wurzel), `bind` (Ruhepose), `inverseBind`, `outerWorld`, `order` | alle Vektoren: ein Eintrag pro Joint, **Index = Platz in der Skin** (den auch die Vertices benutzen) |
| `Skeleton::order` | | Berechnungsreihenfolge, **Eltern vor Kindern** (glTF erlaubt jede Joint-Reihenfolge, der Loader sortiert) |
| `Skeleton::outerWorld` | nur für Wurzeln | Welt-Matrix des Nodes über dem Skelett (z.B. "Armature"), wird vor die Wurzel gerechnet |
| `Skeleton::inverseBind` | | macht aus einem Mesh-Punkt (Bind-Pose) einen Punkt im Joint-Raum |
| `Channel` | `joint`, `path` (`Translation`/`Rotation`/`Scale`), `interp` (`Step`/`Linear`), `times[]`, `values[]` (vec4) | Keyframes EINER Eigenschaft EINES Joints. Rotation: xyzw (glTF-Reihenfolge) |
| `Clip` | `name`, `duration` (= letzte Keyframe-Zeit), `channels` | eine Animation |
| `AnimData` | `skeleton`, `clips`, `findClip(name)` (Index oder -1) | alles, was der Loader liefert und der Animator braucht |

### `Animator` (`anim/animator.hpp/.cpp`)
| Befehl | Variablen | Warum / was |
|---|---|---|
| `a.setData(&model.anim())` | `data` (Zeiger, gehört dem Modell) | Skelett + Clips setzen. Danach `bones()` = Bind-Pose. Modell muss länger leben |
| `a.play(index/name, loop=true, speed=1)` | `clipIndex`, `t` = 0, `loops`, `speedFactor` | Clip starten, Zeit 0, Matrizen neu. `false` bei unbekanntem Clip (nichts ändert sich) |
| `a.update(dt)` | | `setTime(t + dt * speed)`. **jeden Frame** |
| `a.setTime(t)` | `t` | Zeit direkt setzen (z.B. vom Server). Loop: `t` wird in 0..Dauer gewickelt (auch negativ). Ohne Loop: auf 0..Dauer begrenzt |
| `a.stop()` | | kein Clip, Bind-Pose |
| `a.evaluate()` | `boneMatrices` | Matrizen neu rechnen (machen play/update/setTime schon) |
| `a.bones()` | `boneMatrices` | pro Joint `JointWelt * InverseBind`, gleiche Reihenfolge wie die Joints im Mesh |
| `a.clip()`, `time()`, `speed()`, `looping()`, `duration()`, `finished()` | | Zustand lesen. `finished()` nur ohne Loop |
| `Animator::evaluate(skel, clip, t, out)` | `clip == nullptr` → Bind-Pose | die Rechnung selbst, `static` |

**Was `evaluate` rechnet (pro Joint):**
1. Lokale Pose = Ruhepose (`bind`), darüber die Channels: Keyframe-Paar suchen (`std::upper_bound` auf `times`), `a = (t - t0) / (t1 - t0)`. Rotation: `slerp` + `normalize` (kürzester Weg, auch bei `q` und `-q`). Position/Größe: `mix`. `Step`: Wert des linken Keyframes. Vor dem ersten / nach dem letzten Keyframe: Randwert.
2. Lokale Matrix `T * R * S`, Welt = `ElternWelt * lokal` (Wurzel: `outerWorld * lokal`), in `order`.
3. Bone-Matrix = `Welt * inverseBind`.

### `SkinVertex`, `SkinnedMesh` (`render/skinmesh.*`)
| Name | Inhalt | Warum / was |
|---|---|---|
| `SkinVertex` | wie `Vertex` (x,y,z, r,g,b, u,v) + `Uint8 joints[4]` + `float weights[4]` | `joints[k]` = Joint-Index, `weights[k]` = Stärke. Ungenutzt: Joint 0, Gewicht 0 |
| `MAX_BONES` | 64 | steht auch in `skin.vert` (`bones[64]`). Beides zusammen ändern |
| `SkinMeshData` | `vertices`, `indices` (Uint16) | Rohdaten |
| `mesh.create(dev, data)` | | lehnt Joint-Index >= `MAX_BONES`, leere Daten und zweiten Aufruf ab. Benutzt `Mesh::createRaw` (rohe Bytes hochladen) |
| `Mesh::createRaw(dev, bytes, size, indices)` | | `Mesh::create` ruft das jetzt auch auf. Für jedes andere Vertex-Format nutzbar |

### `SkinnedModel` (`assets/skinmodel.*`)
| Befehl | Warum / was |
|---|---|
| `m.load(dev, "assets/skin.glb", smooth=false)` | Nimmt die **erste** Skin. Alle Meshes mit dieser Skin werden **ein** `SkinnedMesh`. Die Node-Matrix dieser Meshes wird ignoriert (so verlangt es glTF). Liest Joints, Ruhepose (TRS oder `matrix`), Inverse-Bind-Matrizen (fehlen sie: Einheitsmatrizen), alle Animationen. Channels, die keinen Joint der Skin bewegen (oder Morph Weights), werden übersprungen und gezählt im Log |
| `m.mesh()`, `m.texture()` | für `SkinnedObject` (`texture()` = nullptr ohne Textur) |
| `m.anim()` | `AnimData` für `Animator::setData` |
| Fehler (`false` + Log) | keine Skin, mehr als 64 Joints, Joint-Index außerhalb, fehlende JOINTS_0/WEIGHTS_0, mehr als 65535 Vertices, Schleife in der Hierarchie |
| Grenzen | max. 4 Joints pro Ecke, `LINEAR` und `STEP`; `CUBICSPLINE` wird wie `LINEAR` behandelt (Tangenten ignoriert, steht im Log). Gewichte werden auf Summe 1 normiert (alle 0 = Joint 0) |

### Zeichnen
| Befehl | Variablen | Warum / was |
|---|---|---|
| `SkinnedObject` | `mesh`, `texture` (nullptr = weiß), `bones` (Zeiger auf `Animator::bones()`, nullptr = Bind-Pose), `transform` | wie `Object`, besitzt nichts |
| `gpu.draw(skinnedObj, viewProj)` | | zwischen `beginPass` und `endPass`, mischbar mit `draw(Object, ...)` in beliebiger Reihenfolge (`usePipeline` bindet nur bei Wechsel neu). Schickt Uniform Slot 0 = `mvp`, Slot 1 = 64 Bone-Matrizen (4096 Bytes, fehlende = Einheitsmatrix) |
| `Gpu::createSkinPipeline()` | `skinPipeline` | zweite Pipeline: wie die erste (Depth, Culling, `basic.frag`), aber `skin.vert` (2 Uniforms) und `SkinVertex` (5 Attribute, Joints als `UBYTE4` = `uvec4`) |
| `Gpu::buildPipeline(...)` | | baut beide Pipelines (gemeinsamer Code) |

**`skin.vert`:** `skin = w.x*bones[j.x] + w.y*bones[j.y] + w.z*bones[j.z] + w.w*bones[j.w]; gl_Position = mvp * skin * vec4(pos, 1);` Uniforms: `set=1 binding=0` = `mvp`, `set=1 binding=1` = `bones[64]`.

**Benutzung:**
```cpp
SkinnedModel model;  model.load(gpu.getDevice(), "assets/skin.glb");   // NACH Gpu anlegen
Animator anim;       anim.setData(&model.anim());  anim.play("bend");
SkinnedObject o;     o.mesh = model.mesh();  o.texture = model.texture();  o.bones = &anim.bones();
// jeden Frame:
anim.update(dt);
gpu.draw(o, viewProj);                 // zwischen beginPass und endPass
```
Viele Figuren mit demselben Modell: ein `SkinnedModel`, pro Figur ein `Animator` und ein `SkinnedObject`.

**Testdaten und Tests:**
- `python tools/make_test_skin_glb.py` erzeugt `assets/skin.glb` (Säule mit 3 Joints, absichtlich vertauschte Joint-Reihenfolge, Node über der Wurzel, Mesh-Node bei z = 5 der ignoriert werden muss, Clips "bend" (LINEAR) und "snap" (STEP)).
- `tests/anim_test.cpp` (Ziel `anim_test`, Fenster + GPU nötig): Mathe (Slerp, Step, Randwerte, kaputte Channels), Loader (Joints, Eltern, `order`, Inverse-Bind, Clips), Pose von Hand gerechnet, Animator (Loop, Ende, negative Zeit, Speed, Stop), Fehlerfälle. Ausgabe "N bestanden, M fehlgeschlagen", Exit-Code 0 = gut.
- `examples/skeldemo.cpp`: drei Säulen, ein Modell, drei Animatoren. `1`/`2` = Clip, `P` = Pause.

---

## Muster, die sich wiederholen

- **Info-Struct anlegen mit `= {}`**: setzt alles auf 0, du füllst nur, was du brauchst.
- **Erzeugen → benutzen → freigeben**: jedes `SDL_Create...` hat ein `SDL_Release...`. Alles im Destruktor, rückwärts.
- **Fehler prüfen**: Create-Funktionen geben `nullptr`, andere `false`. Dann `SDL_Log("%s", SDL_GetError())`.
- **`location`** im Shader = Port. `binding` = Slot beim Bind/Push. `set` ist bei SDL_GPU festgelegt: Vertex-Uniforms `1`, Fragment-Samplers `2`, Fragment-Uniforms `3`.
- **Info-Struct anlegen mit `= {}`**: setzt alles auf 0, du füllst nur, was du brauchst.
- **Erzeugen → benutzen → freigeben**: jedes `SDL_Create...` hat ein `SDL_Release...`. Alles im Destruktor, rückwärts.
- **Fehler prüfen**: Create-Funktionen geben `nullptr`, andere `false`. Dann `SDL_Log("%s", SDL_GetError())`.
- **`location`** im Shader = Port. `binding` = Slot beim Bind/Push. `set` ist bei SDL_GPU festgelegt: Vertex-Uniforms `1`, Fragment-Samplers `2`, Fragment-Uniforms `3`.
