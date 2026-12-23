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
    vec2 q = abs(p) / vec2(.68, .36);
    vec3 bg = vec3(.012, .024, .059);
    vec3 c = .58 + .42 * cos(float(pc.mode) + vec3(2.1, 0., 4.2) + .79 * floor(uv.x * 9.));
    c *= .4 + .52 * step(.045, fract(uv.x * 9.));
    if (p.y < -.13)
    {
        c = vec3(floor(uv.x * 16.) / 16.);
    }
    if (abs(p.y) < .015 || abs(p.x) < .002)
    {
        c = vec3(.94);
    }
    if (abs(length(p) - .23) < .005)
    {
        c = vec3(.04);
    }
    if (p.y > .29)
    {
        c = vec3(.16, .89, .68) * step(1. + floor(uv.x * 20.), pc.data.z);
    }
    color = vec4(max(q.x, q.y) < 1. ? c : bg, 1.);
}
