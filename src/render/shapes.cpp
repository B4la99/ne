#include "render/shapes.hpp"


MeshData cubeData(){

    MeshData d;

    // 6 Seiten * 4 Ecken = 24, weil jede Seite eigene u,v braucht
    // Pro Seite immer die gleiche Reihenfolge: unten links, unten rechts, oben rechts, oben links
    // (von aussen gesehen, gegen den Uhrzeigersinn). u,v: 0,0 = oben links im Bild.
    d.vertices = {
        // vorne
        {-0.5f,-0.5f, 0.5f, 1,1,1, 0,1}, { 0.5f,-0.5f, 0.5f, 1,1,1, 1,1}, { 0.5f, 0.5f, 0.5f, 1,1,1, 1,0}, {-0.5f, 0.5f, 0.5f, 1,1,1, 0,0},
        // hinten
        { 0.5f,-0.5f,-0.5f, 1,1,1, 0,1}, {-0.5f,-0.5f,-0.5f, 1,1,1, 1,1}, {-0.5f, 0.5f,-0.5f, 1,1,1, 1,0}, { 0.5f, 0.5f,-0.5f, 1,1,1, 0,0},
        // rechts
        { 0.5f,-0.5f, 0.5f, 1,1,1, 0,1}, { 0.5f,-0.5f,-0.5f, 1,1,1, 1,1}, { 0.5f, 0.5f,-0.5f, 1,1,1, 1,0}, { 0.5f, 0.5f, 0.5f, 1,1,1, 0,0},
        // links
        {-0.5f,-0.5f,-0.5f, 1,1,1, 0,1}, {-0.5f,-0.5f, 0.5f, 1,1,1, 1,1}, {-0.5f, 0.5f, 0.5f, 1,1,1, 1,0}, {-0.5f, 0.5f,-0.5f, 1,1,1, 0,0},
        // oben
        {-0.5f, 0.5f, 0.5f, 1,1,1, 0,1}, { 0.5f, 0.5f, 0.5f, 1,1,1, 1,1}, { 0.5f, 0.5f,-0.5f, 1,1,1, 1,0}, {-0.5f, 0.5f,-0.5f, 1,1,1, 0,0},
        // unten
        {-0.5f,-0.5f,-0.5f, 1,1,1, 0,1}, { 0.5f,-0.5f,-0.5f, 1,1,1, 1,1}, { 0.5f,-0.5f, 0.5f, 1,1,1, 1,0}, {-0.5f,-0.5f, 0.5f, 1,1,1, 0,0},
    };

    // Pro Seite 2 Dreiecke: 0-1-2 und 2-3-0
    d.indices = {
         0, 1, 2,   2, 3, 0,
         4, 5, 6,   6, 7, 4,
         8, 9,10,  10,11, 8,
        12,13,14,  14,15,12,
        16,17,18,  18,19,16,
        20,21,22,  22,23,20,
    };

    return d;
}


MeshData quadData(float uvRepeat){

    MeshData d;

    // unten links, unten rechts, oben rechts, oben links (von vorne gesehen)
    d.vertices = {
        {-0.5f,-0.5f, 0.0f, 1,1,1, 0.0f,     uvRepeat},
        { 0.5f,-0.5f, 0.0f, 1,1,1, uvRepeat, uvRepeat},
        { 0.5f, 0.5f, 0.0f, 1,1,1, uvRepeat, 0.0f},
        {-0.5f, 0.5f, 0.0f, 1,1,1, 0.0f,     0.0f},
    };
    d.indices = {0, 1, 2,   2, 3, 0};

    return d;
}
