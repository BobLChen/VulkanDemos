#version 460
#extension GL_EXT_demote_to_helper_invocation : require
#extension GL_EXT_terminate_invocation : require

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

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    vec2 q = fract(p * (8. + pc.value * 17.)) - .5;
    float r = length(q);
    float f = .32 + .09 * cos(length(p) * 18. - pc.time);
    float bevel = abs(f - r);
    float width = max(fwidth(r), .004);
    if (pc.mode == 1 && r > f)
    {
        demote;
    }
    if (pc.mode == 2 && r < f)
    {
        terminateInvocation;
    }
    vec3 c = .49 + .45 * cos(vec3(.5, 2.8, 4.) + uv.x * 4. + .32 * pc.time);
    color = vec4(c * (.47 + .51 * (.5 + q.y)) + vec3(1.) * (1. - smoothstep(0., width * 2., bevel)), 1);
}
