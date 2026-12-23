#version 460

layout (location = 0) flat in vec3 paint;
layout (location = 1) in vec2 local;
layout (location = 0) out vec4 color;

void main()
{
    color = vec4(paint * (1. - .19 * dot(local, local)), 1);
}
