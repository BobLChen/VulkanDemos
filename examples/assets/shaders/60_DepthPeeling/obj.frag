#version 450

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec3 inNormal;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    vec2 p = inUV - 0.5;
    vec2 line = abs(fract(p * 18.0 + 0.5) - 0.5) / max(fwidth(p * 18.0), vec2(0.0001));
    float grid = 1.0 - smoothstep(0.0, 1.0, min(line.x, line.y));
    vec3 base = mix(vec3(0.18, 0.105, 0.22), vec3(0.018, 0.045, 0.09), smoothstep(0.0, 0.58, length(p)));
    outFragColor = vec4(base + grid * vec3(0.09, 0.083, 0.062), 1.0);
}