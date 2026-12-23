#version 460

layout (location = 0) in vec3 paint;
layout (location = 0) out vec4 color;

void main()
{
    color = vec4(paint, 1);
}
