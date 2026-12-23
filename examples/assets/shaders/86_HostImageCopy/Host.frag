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
layout (binding = 0) uniform sampler2D atlas;
layout (binding = 1) uniform Color
{
    vec4 tint;
};

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    vec2 q = p;
    if (pc.mode == 1)
    {
        float a = abs(mod(atan(p.y, p.x) + pc.time * .35, .785398) - .392699);
        q = vec2(cos(a), sin(a)) * length(p) * (1. + pc.value * 4.);
    }
    if (pc.mode == 2)
    {
        q = p * .13 + vec2(.22 * cos(pc.time), .18 * sin(pc.time));
    }
    color = texture(atlas, q + .5) * tint;
}
