#version 450

layout(points) in;
layout(triangle_strip, max_vertices = 5) out;
in gl_PerVertex { vec4 gl_Position; } gl_in[];
layout(location = 0) out vec3 outColor;
layout(binding = 0) uniform MVPBlock {
    mat4 modelMatrix;
    mat4 viewMatrix;
    mat4 projectionMatrix;
} uboMVP;

// This stage emits triangles, so it needs no geometry point-size capability.
void corner(vec2 offset, vec3 color)
{
    outColor = color;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix *
                  (gl_in[0].gl_Position + vec4(offset, 0.0, 0.0));
    EmitVertex();
}

void main()
{
    corner(vec2(-2, -2), vec3(1, 0, 0));
    corner(vec2( 2, -2), vec3(0, 1, 0));
    corner(vec2(-2,  2), vec3(0, 0, 1));
    corner(vec2( 2,  2), vec3(1, 1, 0));
    corner(vec2( 0,  4), vec3(0, 1, 1));
    EndPrimitive();
}
