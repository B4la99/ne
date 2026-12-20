#pragma once
#include "render/mesh.hpp"


// Fertige Formen. Sie liefern nur die Daten, auf die GPU kommen sie mit Mesh::create.
// Beispiel:  Mesh cube;  cube.create(gpu.getDevice(), cubeData());

// Wuerfel 1 x 1 x 1, Mitte im Ursprung. Jede Seite zeigt das ganze Bild, Farbe weiss.
MeshData cubeData();

// Flaeche 1 x 1 in der XY-Ebene, Mitte im Ursprung, Vorderseite zeigt nach +Z.
// uvRepeat: wie oft das Bild darauf wiederholt wird (z.B. 20 fuer einen Boden)
// Boden: rot.x = -pi/2 (liegt flach, Vorderseite zeigt nach oben) und scale (breite, tiefe, 1)
MeshData quadData(float uvRepeat = 1.0f);
