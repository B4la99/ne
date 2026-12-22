#version 450
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;
layout(location = 3) in uvec4 inJoints;     // welche 4 Joints diese Ecke bewegen
layout(location = 4) in vec4 inWeights;     // wie stark (Summe = 1)
layout(location = 0) out vec3 color;
layout(location = 1) out vec2 uv;

layout(set = 1, binding = 0) uniform Camera {
    mat4 mvp;
};

// Bone-Matrizen: pro Joint JointWelt * InverseBind (Animator::bones). Muss zu MAX_BONES passen.
layout(set = 1, binding = 1) uniform Bones {
    mat4 bones[64];
};

void main() {
    // Die vier Joint-Matrizen nach Gewicht mischen, dann die Ecke damit bewegen
    mat4 skin = inWeights.x * bones[inJoints.x]
              + inWeights.y * bones[inJoints.y]
              + inWeights.z * bones[inJoints.z]
              + inWeights.w * bones[inJoints.w];
    gl_Position = mvp * skin * vec4(pos, 1.0);
    color = inColor;
    uv = inUV;
}
