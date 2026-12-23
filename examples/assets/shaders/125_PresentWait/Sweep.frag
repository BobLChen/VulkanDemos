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
    float r = length(p), a = atan(p.y, p.x);
    float t = fract((a - pc.time * (.8 + pc.value * 4.)) / 6.283185);
    vec3 tint = .52 + .43 * cos(vec3(.6, 2.8, 4.7) + float(pc.mode) * 1.7);
    float line = step(.94, fract(r * 12.)) * .23;
    float dash = step(.465, r) * step(r, .485) * step(.35, fract(a * 9.55));
    float k = (pow(t, 4.) + line) * step(r, .45) + dash;
    color = vec4(vec3(.018, .036, .08) + k * tint, 1.);
}
