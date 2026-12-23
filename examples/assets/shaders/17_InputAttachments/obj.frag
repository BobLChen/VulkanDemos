#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec3 inPosition;

layout (location = 0) out vec4 outFragColor;
layout (location = 1) out vec4 outNormal;

void main()
{
    vec3 n = normalize(inNormal);
    outNormal = vec4(n * 0.5 + 0.5, 1.0);
    outFragColor = vec4(studioLight(n, vec3(0.86, 0.69, 0.48), 0.18), 1.0);
}
