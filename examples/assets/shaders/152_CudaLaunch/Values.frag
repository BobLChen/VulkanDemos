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

layout (binding = 0, std430) readonly buffer Table
{
    uint values[];
};

void main()
{
    vec2 p = uv * 16.;
    float n = float(values[int(p.x) + 16 * int(p.y)]) / 255.;
    vec3 ink = .5 + .48 * cos(6.283 * n + vec3(0., 2., 4.) + .24 * pc.time);
    vec2 d = abs(fract(p) - .5);
    color = vec4(mix(vec3(.015, .031, .08), ink, 1. - smoothstep(.42, .48, max(d.x, d.y))), 1.);
}
