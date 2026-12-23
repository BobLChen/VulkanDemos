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
    vec2 p = (uv - .5) * vec2(pc.aspect, 1);
    float a = length(p);
    float w = atan(p.y, p.x) + pc.time * .24;
    float ring = sin(a * (290. + pc.value * 540.) + w * 12.);
    float blade = cos(w * 48. + a * 11.);
    vec3 tint = mix(vec3(.04, .17, .26), vec3(.24, .96, .92), .5 + .5 * blade);
    tint = mix(tint, vec3(.99, .49, .19), smoothstep(.24, .25, a));
    float intensity = .18 + .82 * smoothstep(-.2, .2, ring);
    color = vec4(mix(vec3(.012, .023, .06), tint * intensity, 1. - smoothstep(.46, .49, a)), 1);
}
