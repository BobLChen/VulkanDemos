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
    vec2 p = uv * vec2(24., 9.);
    float t = pc.time * (3. + pc.value * 12.);
    float h = fract((floor(p.x) - t + floor(p.y) * 1.7) / 24.);
    vec3 c = .6 + .37 * cos(vec3(.2, 2.2, 4.4) + float(pc.mode) * 1.9 + h * 2.);
    float w = step(.085, fract(p.x)) * step(.09, fract(p.y));
    color = vec4(vec3(.012, .026, .062) + w * c * (.12 + .88 * pow(h, 3.)), 1.);
}
