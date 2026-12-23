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
    vec2 p = uv - .5;
    float r = length(p * vec2(pc.aspect, 1.));
    float a = fract(.5 + atan(p.y, p.x * pc.aspect) / 6.283185);
    vec3 c = vec3(.019, .038, .091);
    for (int i = 0; i < 2; i++)
    {
        float n = pc.data[i];
        float band = abs(r - (.34 - .126 * float(i)));
        vec3 ink = i == 0 ? vec3(.19, .82, .88) : vec3(1., .64, .22);
        float tick = step(.06, fract(a * n)) * step(.5, n);
        c +=
            ink * (.085 + tick * (.7 + .2 * cos(a * 6.28 - pc.time))) * (1. - smoothstep(.038, .042, band));
    }
    color = vec4(c, 1.);
}
