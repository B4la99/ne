#version 450
layout(location = 0) in vec3 pos;       // aus dem Vertex Buffer
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;       // Textur-Koordinate
layout(location = 0) out vec3 color;    // an den Fragment Shader
layout(location = 1) out vec2 uv;

layout(set = 1, binding = 0) uniform Camera {
    mat4 mvp;
};

void main() {
    gl_Position = mvp * vec4(pos, 1.0);
    color = inColor;
    uv = inUV;
}
