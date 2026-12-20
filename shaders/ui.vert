#version 450
layout(location = 0) in vec2 pos;        // Pixel-Position (0,0 = oben links)
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec4 inColor;    // Farbe MIT Alpha (Durchsichtigkeit)
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 color;

layout(set = 1, binding = 0) uniform Ortho {
    mat4 proj;                           // rechnet Pixel in Bildschirm-Koordinaten um
};

void main() {
    gl_Position = proj * vec4(pos, 0.0, 1.0);
    uv = inUV;
    color = inColor;
}
