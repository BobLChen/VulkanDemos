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

layout (binding = 0, std430) readonly buffer Bins
{
    vec4 bins[];
};

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    float x = pc.mode == 0 ? atan(p.y, p.x) / 6.2831853 + .5 : uv.x;
    float r = pc.mode == 0 ? length(p) : abs(p.y);
    vec4 b = bins[clamp(int(x * 128.), 0, 127)];
    float v = (.2 + pc.value * .8) * b.x;
    float a = smoothstep(.04, .12, fract(x * 128.));
    vec3 tint = mix(vec3(.12, .91, .82), vec3(.87, .21, .75), sin(b.w * 6.28) * .5 + .5);
    float d = max(r - .11 - .4 * v, .112 - r);
    if (pc.mode == 1)
    {
        d = r - .035 - .41 * v;
    }
    if (pc.mode == 2)
    {
        d = min(abs(p.y - .17 - b.y * .16), abs(p.y + .17 - b.z * .35)) - .024;
    }
    float ticks = mod(r * 80., 1.);
    vec3 rgb = vec3(.015, .031, .072) + tint * (.017 + .20 * exp(-abs(d) * 26.));
    rgb += tint * (1. - smoothstep(-.001, .002, d)) * a * (.56 + .44 * step(.12, ticks));
    color = vec4(rgb, 1);
}
