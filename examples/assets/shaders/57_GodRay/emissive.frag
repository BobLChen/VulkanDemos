#version 450

layout (location = 0) in vec2 inUV;
layout (binding = 1) uniform sampler2D sceneDepth;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    // The color-only light pass reads the preserved scene depth at the same pixel.
    float depth = texelFetch(sceneDepth, ivec2(gl_FragCoord.xy), 0).r;
    if (gl_FragCoord.z >= depth) discard;
    outFragColor.xyz = vec3(1.0, 1.0, 1.0);
    outFragColor.w   = 1.0;
}