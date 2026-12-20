#version 450
layout(location = 0) in vec3 color;
layout(location = 1) in vec2 uv;
layout(location = 0) out vec4 outColor;

// Fragment-Texturen: set = 2 (bei SDL_GPU festgelegt)
layout(set = 2, binding = 0) uniform sampler2D tex;

void main() {
    // Pixel aus dem Bild, getoent mit der Vertex-Farbe
    outColor = texture(tex, uv) * vec4(color, 1.0);
}
