#version 450

layout (location = 0) in vec2 inUV0;

layout (binding  = 1) uniform sampler2D depthTexture;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    float depth = texture(depthTexture, inUV0).r;
    // depth = (depth - 0.95) / (1.0 - 0.95);
    vec3 ink = mix(vec3(0.16, 0.91, 0.80), vec3(0.037, 0.082, 0.15), clamp(depth, 0.0, 1.0));
    outFragColor = vec4(ink, 1.0);
}