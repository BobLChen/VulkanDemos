#version 450
#extension GL_GOOGLE_include_directive : require
#include "Studio.glsl"

layout (location = 0) in vec3 inNormal;

layout (location = 0) out vec4 outFragColor;

void main()
{
    outFragColor = vec4(studioLight(inNormal, vec3(0.18, 0.76, 0.73), 0.55), 1.0);
}
