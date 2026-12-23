#version 460
#extension GL_EXT_shader_quad_control : require
#extension GL_EXT_maximal_reconvergence : require
#extension GL_KHR_shader_subgroup_vote : require

layout (full_quads) in;
layout (quad_derivatives) in;
layout (location = 0) in vec2 uv;
layout (location = 0) out vec4 color;
layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;

void main() [[maximally_reconverges]]
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    float a = atan(p.y, p.x);
    float ring = length(p) * (.5 + pc.value) * 73. + sin(7. * a + pc.time) * 1.7;
    bool mark = fract(ring) < .43;
    vec3 ink = vec3(.08, .34, .62);
    if (mark)
    {
        ink = vec3(.91, .62, .15);
    }
    bool anyMark = subgroupQuadAny(mark);
    bool full = subgroupQuadAll(mark);
    if (pc.mode == 1)
    {
        ink = anyMark ? vec3(.18, .86, .71) : vec3(.04, .11, .21);
    }
    if (pc.mode == 2)
    {
        ink = anyMark && !full ? vec3(1., .68, .18) : vec3(.02, .045, .09);
    }
    color = vec4(ink, 1.);
}
