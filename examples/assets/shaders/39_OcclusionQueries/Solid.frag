#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec3 inNormal;

layout (location = 0) out vec4 outFragColor;

void main()
{
    vec3 light = studioLight(inNormal, vec3(0.32, 0.79, 0.88), 0.32);
    // The floor is flat in world space. Keep it darker than the query objects.
    outFragColor = vec4(fwidth(inNormal.y) < 0.000001 && abs(inNormal.y) > 0.9999 ? vec3(0.045, 0.117, 0.18) : light, 1.0);
}
