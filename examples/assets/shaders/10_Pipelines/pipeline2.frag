#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec3 inNormal;

layout (location = 0) out vec4 outFragColor;

void main()
{
    outFragColor = vec4(studioLight(inNormal, vec3(0.63, 0.43, 0.95), 0.52), 1.0);
}
