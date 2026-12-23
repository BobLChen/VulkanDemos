#version 460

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
    p.x += .07 * sin(pc.time);
    vec2 q = fract(p * 4.) * 2. - 1.;
    float z = sqrt(max(0., 1. - dot(q, q)));
    color = vec4(vec3(q, z) * .5 + .5, step(.1, z));
}
