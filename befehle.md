# Befehlsliste der Engine

Spalten: **Befehl** | **Variablen (was steht wo)** | **Warum / was er macht**
Status: ✅ benutzen wir schon, 🔜 kommt noch.

Namensregel in SDL: `SDL_Create...` erzeugt etwas, `SDL_Release...` / `SDL_Destroy...` gibt es wieder frei.
Alles, was du erzeugst, musst du selbst freigeben, im Destruktor, in umgekehrter Reihenfolge.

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

## Muster, die sich wiederholen

- **Info-Struct anlegen mit `= {}`**: setzt alles auf 0, du füllst nur, was du brauchst.
- **Erzeugen → benutzen → freigeben**: jedes `SDL_Create...` hat ein `SDL_Release...`. Alles im Destruktor, rückwärts.
- **Fehler prüfen**: Create-Funktionen geben `nullptr`, andere `false`. Dann `SDL_Log("%s", SDL_GetError())`.
- **`location`** im Shader = Port. `binding` = Slot beim Bind/Push. `set` ist bei SDL_GPU festgelegt: Vertex-Uniforms `1`, Fragment-Samplers `2`, Fragment-Uniforms `3`.
