#version 450

layout (location = 0) in vec3 inColor;
layout (location = 0) out vec4 outFragColor;

void main() 
{
    outFragColor = vec4(mix(vec3(0.20, 0.92, 0.92), vec3(1.0, 0.67, 0.25), clamp(inColor.r, 0.0, 1.0)), 1);
}