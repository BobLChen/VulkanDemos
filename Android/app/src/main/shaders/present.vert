#version 450
layout(push_constant) uniform Orientation { uint transform; } surface;
layout(location = 0) out vec2 uv;

void main()
{
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
    // Sample at the inverse of the requested VkSurfaceTransformFlagBitsKHR.
    uint t = surface.transform;
    if ((t & (2u | 32u)) != 0) uv = vec2(p.y, 1.0 - p.x);
    else if ((t & (4u | 64u)) != 0) uv = 1.0 - p;
    else if ((t & (8u | 128u)) != 0) uv = vec2(1.0 - p.y, p.x);
    else uv = p;
    if ((t & 0xf0u) != 0) uv.x = 1.0 - uv.x;
}
