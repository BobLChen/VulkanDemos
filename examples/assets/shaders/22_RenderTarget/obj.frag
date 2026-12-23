#version 450
#extension GL_GOOGLE_include_directive : require
#include "../9_LoadMesh/Studio.glsl"

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec3 inNormal;

layout (binding  = 1) uniform sampler2D diffuseMap;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    vec4 diffuse  = texture(diffuseMap, inUV);
    diffuse.rgb = studioLight(inNormal, diffuse.rgb, 0.14);
    outFragColor  = diffuse;
}