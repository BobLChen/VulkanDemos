#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec2 inUV0;
layout (location = 1) in vec3 inNormal;

layout (location = 0) out vec4 outFragColor;

void main()
{
    outFragColor = vec4(studioLight(inNormal, vec3(0.84, 0.72, 0.55), 0.16), 1.0);
}
