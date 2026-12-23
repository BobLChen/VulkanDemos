#version 450

layout(points) in;
layout(triangle_strip, max_vertices = 5) out;
in gl_PerVertex { vec4 gl_Position; } gl_in[];
layout(location = 0) out vec2 local;
layout(location = 1) flat out int house;
layout(binding = 0) uniform MVPBlock {
    mat4 modelMatrix;
    mat4 viewMatrix;
    mat4 projectionMatrix;
} uboMVP;

// This stage emits triangles, so it needs no geometry point-size capability.
void corner(vec2 offset)
{
    local = offset;
    house = gl_PrimitiveIDIn;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix *
                  (gl_in[0].gl_Position + vec4(offset * 5.0, 0.0, 0.0));
    EmitVertex();
}

void main()
{
    corner(vec2(-1.0, -1.0));
    corner(vec2( 1.0, -1.0));
    corner(vec2(-1.0,  0.5));
    corner(vec2( 1.0,  0.5));
    corner(vec2( 0.0,  1.5));
    EndPrimitive();
}
