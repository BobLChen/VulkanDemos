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
    vec3 c = vec3(.02, .033, .068);
    for (int i = 0; i < int(pc.data.x); ++i)
    {
        float a = 6.283185 * float(i) / pc.data.x + pc.time * .26;
        vec2 pos = vec2(cos(a), sin(a)) * .275;
        float d = length(p - pos);
        vec3 tag = mix(vec3(.11, .81, .72), vec3(.42, .4, .98), float(i) / 8.);
        c += tag * (1. - smoothstep(.043, .049, d));
        c += tag * .64 * exp(-abs(d - .08) * 460.);
    }
    color = vec4(c, 1.);
}
