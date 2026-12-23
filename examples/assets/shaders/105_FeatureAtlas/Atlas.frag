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
layout (binding = 0) readonly buffer Status
{
    uvec4 cells[];
};

void main()
{
    vec2 g = (uv - vec2(.39, .09)) / vec2(.58, .82) * pc.data.zw;
    vec3 c = mix(vec3(.02, .042, .089), vec3(.035, .085, .145), uv.x);
    int id = int(g.x) + int(g.y) * int(pc.data.z);
    if (all(greaterThanEqual(g, vec2(0))) && all(lessThan(g, pc.data.zw)) && id < int(pc.data.y))
    {
        uvec4 data = cells[id];
        vec2 p = fract(g);
        vec2 b = abs(p - .5) - vec2(.324, .28);
        float d = length(max(b, vec2(0.))) + min(max(b.x, b.y), 0.);
        vec3 ink = data.x == 2u   ? vec3(.47, .52, .99)
                   : data.x == 1u ? vec3(.12, .74, .68)
                                  : vec3(.17, .235, .32);
        float f = float(data.z) / max(1., float(data.y));
        if (data.y > 0u && p.y > .66)
        {
            ink = p.x < .1 + .8 * f ? vec3(.94, .91, .7) : vec3(.14, .16, .24);
        }
        if (data.w == 0u)
        {
            ink *= .24;
        }
        c = mix(c, ink * (1. - .16 * p.y), 1. - smoothstep(.077, .112, d));
        if (id == int(pc.data.x))
        {
            c += vec3(.99, .68, .24) * (1. - smoothstep(.018, .044, abs(d - .116))) *
                 (.88 + .12 * cos(pc.time * 5.));
        }
    }
    color = vec4(c, 1);
}
