#!/usr/bin/env python3
"""
Erzeugt assets/skin.glb: eine Saeule mit 3 Joints in einer Kette, zum Testen von Skelett und Animation.

Aufruf:  python tools/make_test_skin_glb.py        (benoetigt Pillow)

Was die Datei absichtlich testet:
  - Skelett: Kette wurzel -> mitte -> spitze. In der Skin stehen sie in VERTAUSCHTER Reihenfolge
    (spitze, wurzel, mitte): der Kind-Joint kommt vor dem Eltern-Joint (Berechnungsreihenfolge!)
  - der Node ueber der Wurzel ("armature", um 0.5 in x verschoben) ist kein Joint: seine Matrix muss mitgerechnet werden
  - der Mesh-Node steht bei z = 5: glTF sagt, dass das bei Skin-Meshes ignoriert wird (die Saeule muss bei z = 0 stehen)
  - Inverse-Bind-Matrizen, JOINTS_0 (UBYTE), WEIGHTS_0 (FLOAT), je zwei Joints pro Ring
  - zwei Clips:
      "bend" (Dauer 2 s, LINEAR): wurzel Position, mitte Rotation, spitze Rotation + Skalierung, dazu ein Channel
                                  auf einem Node, der kein Joint ist (muss uebersprungen werden)
      "snap" (Dauer 2 s, STEP):   mitte Rotation springt zwischen 0 und 90 Grad
  - eingebettete PNG-Textur
Die Zahlen der Animation stehen auch in tests/anim_test.cpp. Wer sie aendert, muss den Test anpassen.
"""
import io, json, struct, os, math
from PIL import Image, ImageDraw

AX = 0.5                         # armature ist um AX in x verschoben
HALF = 0.2                       # halbe Breite der Saeule
RING_Y = [0.0, 1.0, 2.0, 3.0]    # 4 Ringe = 3 Segmente

# ---- Mesh: 4 Ringe zu je 4 Ecken, Seiten + Deckel ----
CORNERS = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
positions, texcoords, colors = [], [], []
for r, y in enumerate(RING_Y):
    for k, (cx, cz) in enumerate(CORNERS):
        positions.append((AX + cx * HALF, y, cz * HALF))
        texcoords.append((k % 2, r / 3.0))
        colors.append((1.0, 1.0 - 0.22 * r, 0.35 + 0.2 * r))
# Joint-Platz in der Skin: 0 = spitze, 1 = wurzel, 2 = mitte (absichtlich vertauscht)
J_TIP, J_ROOT, J_MID = 0, 1, 2
RING_JOINTS = [[(J_ROOT, 1.0)],
               [(J_ROOT, 0.5), (J_MID, 0.5)],
               [(J_MID, 0.5), (J_TIP, 0.5)],
               [(J_TIP, 1.0)]]
joints, weights = [], []
for r in range(4):
    jw = RING_JOINTS[r] + [(0, 0.0)] * (4 - len(RING_JOINTS[r]))
    for _ in range(4):
        joints.append(tuple(j for j, _ in jw)); weights.append(tuple(w for _, w in jw))

def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a, b): return sum(x * y for x, y in zip(a, b))

indices = []
def tri(a, b, c, outward):
    """Dreieck so eintragen, dass die Vorderseite (gegen den Uhrzeigersinn) nach aussen zeigt"""
    n = cross(sub(positions[b], positions[a]), sub(positions[c], positions[a]))
    indices.extend([a, b, c] if dot(n, outward) > 0 else [a, c, b])
for r in range(3):
    for k in range(4):
        a, b = r * 4 + k, r * 4 + (k + 1) % 4
        c, d = (r + 1) * 4 + (k + 1) % 4, (r + 1) * 4 + k
        cx = (positions[a][0] + positions[c][0]) / 2 - AX
        cz = (positions[a][2] + positions[c][2]) / 2
        out = (cx, 0, cz)                                   # von der Saeulenachse nach aussen
        tri(a, b, c, out); tri(a, c, d, out)
tri(0, 1, 2, (0, -1, 0)); tri(0, 2, 3, (0, -1, 0))          # Boden
tri(12, 13, 14, (0, 1, 0)); tri(12, 14, 15, (0, 1, 0))      # Deckel

# ---- Textur ----
img = Image.new("RGB", (64, 64), (235, 235, 235))
d = ImageDraw.Draw(img)
for y in range(0, 64, 16): d.line([(0, y), (63, y)], fill=(110, 110, 110), width=2)
d.rectangle([0, 0, 63, 63], outline=(70, 70, 70), width=2)
png = io.BytesIO(); img.save(png, "PNG"); png = png.getvalue()

# ---- Binaerdaten ----
blob = bytearray(); views = []; accessors = []
def add_view(data, target=None):
    while len(blob) % 4: blob.append(0)
    v = {"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}
    if target: v["target"] = target
    views.append(v); blob.extend(data); return len(views) - 1
def add_acc(view, ctype, count, atype, mn=None, mx=None):
    a = {"bufferView": view, "componentType": ctype, "count": count, "type": atype}
    if mn is not None: a["min"], a["max"] = mn, mx
    accessors.append(a); return len(accessors) - 1
FLOAT, USHORT, UBYTE = 5126, 5123, 5121
def pack(fmt, rows): return b"".join(struct.pack(fmt, *r) for r in rows)

n = len(positions)
acc_pos = add_acc(add_view(pack("<3f", positions), 34962), FLOAT, n, "VEC3",
                  [min(p[i] for p in positions) for i in range(3)], [max(p[i] for p in positions) for i in range(3)])
acc_uv  = add_acc(add_view(pack("<2f", texcoords), 34962), FLOAT, n, "VEC2")
acc_col = add_acc(add_view(pack("<3f", colors), 34962), FLOAT, n, "VEC3")
acc_jnt = add_acc(add_view(pack("<4B", joints), 34962), UBYTE, n, "VEC4")
acc_wgt = add_acc(add_view(pack("<4f", weights), 34962), FLOAT, n, "VEC4")
acc_idx = add_acc(add_view(struct.pack("<%dH" % len(indices), *indices), 34963), USHORT, len(indices), "SCALAR")

# Inverse-Bind-Matrizen = Kehrwert der Welt-Position im Bind (nur Verschiebung): spaltenweise
def ibm(x, y, z): return (1,0,0,0, 0,1,0,0, 0,0,1,0, -x,-y,-z,1)
IBM = {J_TIP: ibm(AX, 2, 0), J_ROOT: ibm(AX, 0, 0), J_MID: ibm(AX, 1, 0)}     # in Skin-Reihenfolge schreiben
acc_ibm = add_acc(add_view(pack("<16f", [IBM[j] for j in range(3)])), FLOAT, 3, "MAT4")

# ---- Animationen ----
def rz(deg): a = math.radians(deg) / 2; return (0.0, 0.0, math.sin(a), math.cos(a))
# Node-Nummern: 0 armature, 1 wurzel, 2 mitte, 3 spitze, 4 mesh
a_bend = {"name": "bend", "samplers": [], "channels": []}
a_snap = {"name": "snap", "samplers": [], "channels": []}
def add_chan(a, node, path, times, values, ctype, interp="LINEAR"):
    ai = add_acc(add_view(struct.pack("<%df" % len(times), *times)), FLOAT, len(times), "SCALAR", [min(times)], [max(times)])
    ao = add_acc(add_view(pack("<%df" % len(values[0]), values)), FLOAT, len(values), ctype)
    a["samplers"].append({"input": ai, "output": ao, "interpolation": interp})
    a["channels"].append({"sampler": len(a["samplers"]) - 1, "target": {"node": node, "path": path}})
add_chan(a_bend, 1, "translation", [0, 2], [(0, 0, 0), (2, 0, 0)], "VEC3")
add_chan(a_bend, 2, "rotation", [0, 1, 2], [rz(0), rz(90), rz(0)], "VEC4")
add_chan(a_bend, 3, "rotation", [0, 2], [rz(0), rz(90)], "VEC4")
add_chan(a_bend, 3, "scale", [0, 2], [(1, 1, 1), (1, 2, 1)], "VEC3")
add_chan(a_bend, 4, "translation", [0, 2], [(0, 0, 5), (0, 1, 5)], "VEC3")       # Node ist kein Joint: wird uebersprungen
add_chan(a_snap, 2, "rotation", [0, 1, 2], [rz(0), rz(90), rz(0)], "VEC4", "STEP")

image_view = add_view(png)

nodes = [
    {"name": "armature", "translation": [AX, 0, 0], "children": [1]},
    {"name": "wurzel", "children": [2]},
    {"name": "mitte", "translation": [0, 1, 0], "children": [3]},
    {"name": "spitze", "translation": [0, 1, 0]},
    {"name": "saeule", "mesh": 0, "skin": 0, "translation": [0, 0, 5]},          # wird ignoriert!
]
gltf = {
    "asset": {"version": "2.0", "generator": "make_test_skin_glb.py"},
    "scene": 0, "scenes": [{"nodes": [0, 4]}],
    "nodes": nodes,
    "skins": [{"joints": [3, 1, 2], "inverseBindMatrices": acc_ibm, "skeleton": 1}],     # spitze, wurzel, mitte
    "meshes": [{"name": "saeule", "primitives": [{
        "attributes": {"POSITION": acc_pos, "TEXCOORD_0": acc_uv, "COLOR_0": acc_col,
                       "JOINTS_0": acc_jnt, "WEIGHTS_0": acc_wgt},
        "indices": acc_idx, "material": 0, "mode": 4}]}],
    "materials": [{"name": "mauer", "pbrMetallicRoughness": {
        "baseColorTexture": {"index": 0}, "metallicFactor": 0.0, "roughnessFactor": 1.0}}],
    "textures": [{"source": 0, "sampler": 0}],
    "samplers": [{"magFilter": 9728, "minFilter": 9728}],
    "images": [{"bufferView": image_view, "mimeType": "image/png"}],
    "animations": [a_bend, a_snap],
    "accessors": accessors, "bufferViews": views,
    "buffers": [{"byteLength": 0}],
}
blob.extend(b"\0" * (-len(blob) % 4))
gltf["buffers"][0]["byteLength"] = len(blob)
js = json.dumps(gltf, separators=(",", ":")).encode()
js += b" " * (-len(js) % 4)
total = 12 + 8 + len(js) + 8 + len(blob)
glb = struct.pack("<4sII", b"glTF", 2, total)
glb += struct.pack("<I4s", len(js), b"JSON") + js
glb += struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob)
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "skin.glb")
open(out, "wb").write(glb)
print("geschrieben:", os.path.normpath(out), len(glb), "Bytes")
