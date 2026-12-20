#version 450
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 color;
layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform sampler2D tex;

void main() {
    // Bild * Farbe. Rechtecke benutzen eine weisse Textur, dann zaehlt nur die Farbe.
    outColor = texture(tex, uv) * color;
}
