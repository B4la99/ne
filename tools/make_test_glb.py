#!/usr/bin/env python3
"""
Erzeugt assets/figur.glb: eine kleine Figur aus Quadern, zum Testen des Modell-Loaders.

Warum selbst erzeugen: so ist das Testmodell reproduzierbar und man sieht,
was in einer .glb-Datei steckt. Aufruf:  python tools/make_test_glb.py

Was die Datei absichtlich testet:
  - mehrere Meshes mit je eigener Vertex-Farbe (COLOR_0)
  - eine eingebettete PNG-Textur (Basisfarbe des Materials)
  - verschachtelte Nodes (der Kopf ist ein Kind des Koerpers, beide skaliert)
  - ein Mesh, das von mehreren Nodes benutzt wird (Arme und Beine)
Benoetigt: Pillow (pip install pillow)
"""
import io, json, struct, sys, os
from PIL import Image, ImageDraw

# ---- Wuerfel 1x1x1 (gleiche Daten und Reihenfolge wie cubeData() in shapes.cpp) ----
# je Seite: unten links, unten rechts, oben rechts, oben links (von aussen gesehen)
FACES = [
    [(-.5,-.5, .5),( .5,-.5, .5),( .5, .5, .5),(-.5, .5, .5)],   # vorne
    [( .5,-.5,-.5),(-.5,-.5,-.5),(-.5, .5,-.5),( .5, .5,-.5)],   # hinten
    [( .5,-.5, .5),( .5,-.5,-.5),( .5, .5,-.5),( .5, .5, .5)],   # rechts
    [(-.5,-.5,-.5),(-.5,-.5, .5),(-.5, .5, .5),(-.5, .5,-.5)],   # links
    [(-.5, .5, .5),( .5, .5, .5),( .5, .5,-.5),(-.5, .5,-.5)],   # oben
    [(-.5,-.5,-.5),( .5,-.5,-.5),( .5,-.5, .5),(-.5,-.5, .5)],   # unten
]
UVS = [(0,1),(1,1),(1,0),(0,0)]    # u,v: 0,0 = oben links im Bild (wie in glTF)

positions = [p for face in FACES for p in face]
texcoords = [UVS[i] for _ in FACES for i in range(4)]
indices = []
for f in range(6):
    b = f * 4
    indices += [b, b+1, b+2, b+2, b+3, b]

# ---- Textur: helles Mauermuster in Grautoenen, damit die Vertex-Farben sichtbar bleiben ----
img = Image.new("RGB", (64, 64), (225, 225, 225))
d = ImageDraw.Draw(img)
for y in range(0, 64, 16):
    d.line([(0, y), (63, y)], fill=(140, 140, 140), width=2)
    off = 0 if (y // 16) % 2 == 0 else 16
    for x in range(off, 64, 32):
        d.line([(x, y), (x, y + 15)], fill=(140, 140, 140), width=2)
d.rectangle([0, 0, 63, 63], outline=(90, 90, 90), width=2)
png = io.BytesIO(); img.save(png, "PNG"); png = png.getvalue()

# ---- Binaerdaten zusammenbauen ----
blob = bytearray()
views = []      # bufferViews
def add_view(data, target=None):
    while len(blob) % 4: blob.append(0)             # glTF verlangt 4-Byte-Ausrichtung
    v = {"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}
    if target: v["target"] = target
    views.append(v); blob.extend(data)
    return len(views) - 1

accessors = []
def add_acc(view, ctype, count, atype, mn=None, mx=None):
    a = {"bufferView": view, "componentType": ctype, "count": count, "type": atype}
    if mn is not None: a["min"], a["max"] = mn, mx
    accessors.append(a); return len(accessors) - 1

FLOAT, USHORT = 5126, 5123
pos_data = b"".join(struct.pack("<3f", *p) for p in positions)
acc_pos = add_acc(add_view(pos_data, 34962), FLOAT, 24, "VEC3", [-.5]*3, [.5]*3)
acc_uv  = add_acc(add_view(b"".join(struct.pack("<2f", *t) for t in texcoords), 34962), FLOAT, 24, "VEC2")
acc_idx = add_acc(add_view(struct.pack("<36H", *indices), 34963), USHORT, 36, "SCALAR")

def color_acc(rgb):
    return add_acc(add_view(struct.pack("<3f", *rgb) * 24, 34962), FLOAT, 24, "VEC3")

COLORS = {"koerper": (0.20, 0.40, 0.90), "kopf": (1.00, 0.80, 0.60), "glieder": (0.30, 0.30, 0.35)}
meshes, mesh_id = [], {}
for name, rgb in COLORS.items():
    mesh_id[name] = len(meshes)
    meshes.append({"name": name, "primitives": [{
        "attributes": {"POSITION": acc_pos, "TEXCOORD_0": acc_uv, "COLOR_0": color_acc(rgb)},
        "indices": acc_idx, "material": 0, "mode": 4}]})        # mode 4 = Dreiecke

image_view = add_view(png)

# ---- Nodes: Figur, Fuesse auf y = 0 ----
# Kopf ist Kind des Koerpers. Koerper-Skalierung (0.8, 1.0, 0.4) wirkt auch auf das Kind,
# deshalb gleicht die Kopf-Skalierung sie aus: Welt-Groesse Kopf = 0.6 in jeder Achse.
nodes = [
    {"name": "figur", "children": [1, 3, 4, 5, 6]},
    {"name": "koerper", "mesh": mesh_id["koerper"], "translation": [0, 1.2, 0],
     "scale": [0.8, 1.0, 0.4], "children": [2]},
    {"name": "kopf", "mesh": mesh_id["kopf"], "translation": [0, 0.8, 0],
     "scale": [0.6/0.8, 0.6/1.0, 0.6/0.4]},
    {"name": "arm_links",  "mesh": mesh_id["glieder"], "translation": [-0.55, 1.25, 0], "scale": [0.25, 0.9, 0.25]},
    {"name": "arm_rechts", "mesh": mesh_id["glieder"], "translation": [ 0.55, 1.25, 0], "scale": [0.25, 0.9, 0.25]},
    {"name": "bein_links",  "mesh": mesh_id["glieder"], "translation": [-0.2, 0.45, 0], "scale": [0.3, 0.9, 0.3]},
    {"name": "bein_rechts", "mesh": mesh_id["glieder"], "translation": [ 0.2, 0.45, 0], "scale": [0.3, 0.9, 0.3]},
]

gltf = {
    "asset": {"version": "2.0", "generator": "make_test_glb.py"},
    "scene": 0, "scenes": [{"nodes": [0]}],
    "nodes": nodes, "meshes": meshes,
    "materials": [{"name": "mauer", "pbrMetallicRoughness": {
        "baseColorTexture": {"index": 0}, "metallicFactor": 0.0, "roughnessFactor": 1.0}}],
    "textures": [{"source": 0, "sampler": 0}],
    "samplers": [{"magFilter": 9728, "minFilter": 9728}],     # 9728 = NEAREST (harte Pixel)
    "images": [{"bufferView": image_view, "mimeType": "image/png"}],
    "accessors": accessors, "bufferViews": views,
    "buffers": [{"byteLength": 0}],      # wird unten nach dem Auffuellen gesetzt
}

# ---- GLB-Datei: Header + JSON-Chunk + BIN-Chunk ----
blob.extend(b"\0" * (-len(blob) % 4))             # erst auffuellen, dann Laenge eintragen
gltf["buffers"][0]["byteLength"] = len(blob)
js = json.dumps(gltf, separators=(",", ":")).encode()
js += b" " * (-len(js) % 4)                       # JSON mit Leerzeichen auffuellen
total = 12 + 8 + len(js) + 8 + len(blob)
glb = struct.pack("<4sII", b"glTF", 2, total)
glb += struct.pack("<I4s", len(js), b"JSON") + js
glb += struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob)

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "figur.glb")
open(out, "wb").write(glb)
print("geschrieben:", os.path.normpath(out), len(glb), "Bytes")
