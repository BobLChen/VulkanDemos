#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec2 inUV0;
layout (location = 1) in vec3 inNormal;

layout (binding = 2) uniform ColorBlock
{
	vec4 color;
} uboColor;

layout (location = 0) out vec4 outFragColor;

void main()
{
    vec3 albedo = mix(vec3(0.10, 0.32, 0.48), vec3(1.0, 0.76, 0.54), uboColor.color.rgb);
    outFragColor = vec4(studioLight(inNormal, albedo, 0.18), uboColor.color.a);
}
