#version 450

layout (location = 0) in vec2 inUV0;

layout (binding  = 1) uniform sampler2D originTexture;
layout (binding  = 2) uniform sampler2D filterTexture;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    vec4 originColor = texture(originTexture, inUV0);
    vec4 filterColor = texture(filterTexture, inUV0) * 10;
    vec3 illuminated = originColor.rgb + filterColor.rgb * vec3(1.0, 0.76, 0.58);
    outFragColor = vec4(1.0 - exp(-1.65 * illuminated) + vec3(0.012, 0.026, 0.065), 1.0);
}