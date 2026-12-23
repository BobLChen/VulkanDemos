#version 450

layout(location = 0) out vec2 uv;
layout(location = 1) flat out int lesson;

void main()
{
    uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(2.0 * uv - 1.0, 0.0, 1.0);
    lesson = gl_InstanceIndex;
}
