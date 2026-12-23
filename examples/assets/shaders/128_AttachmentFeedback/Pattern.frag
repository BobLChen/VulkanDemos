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
    vec2 p = (uv - vec2(.25, .5)) * vec2(pc.aspect, 1.);
    float wave = sin(38. * length(p) + 3. * sin(5. * atan(p.y, p.x) - pc.time) - pc.time * 3.);
    vec3 a = mix(vec3(.025, .049, .13), vec3(.035, .76, .8), .5 + .5 * wave);
    float rings = abs(fract(length(p) * 9. - pc.time * .12) - .5);
    color = vec4(mix(a, vec3(1, .59, .19), 1. - smoothstep(.015, .06, rings)), 1.);
}
