#version 450

layout (location = 0) out vec4 outFragColor;

void main() 
{
    outFragColor = vec4(mix(vec3(0.09, 0.85, 0.85), vec3(1.0, 0.72, 0.28), 0.5 + 0.5 * sin(gl_FragCoord.y * 0.006)), 1.0);
}