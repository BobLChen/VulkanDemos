#version 460

layout (location = 0) in vec2 xy;
layout (location = 1) in float tint;
layout (location = 0) out vec3 data;

void main()
{
    data = vec3(gl_VertexIndex & 1, (gl_VertexIndex >> 1) & 1, tint);
    gl_Position = vec4(xy, 0, 1);
}
