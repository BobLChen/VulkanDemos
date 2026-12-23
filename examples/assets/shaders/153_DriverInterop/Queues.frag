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
    float a = atan(p.y, p.x) / 6.283185 + .5;
    float n = min(64., pc.data[pc.mode]);
    vec3 c = vec3(.018, .041, .085);
    float arc = abs(length(p) - .3);
    vec3 ink = .55 + .45 * cos(vec3(2.5, .4, 0.) + float(pc.mode) * 1.46);
    c += ink * (1. - smoothstep(.047, .051, arc)) * (.12 + .76 * step(.07, fract(a * n)) * step(.5, n));
    c += ink * .52 * exp(-abs(length(p) - .18 - .01 * cos(a * 50.265 - pc.time)) * 186.);
    color = vec4(c, 1.);
}
