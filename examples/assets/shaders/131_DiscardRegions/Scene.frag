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
    float f = sin(17. * p.x + 4. * p.y + pc.time) + cos(21. * p.y - 2. * pc.time);
    vec3 ink = mix(vec3(.01, .14, .32), vec3(.1, .83, .85), .5 + .25 * f);
    ink = mix(ink, vec3(.98, .71, .23), 1. - smoothstep(.024, .09, abs(f - .52)));
    color = vec4(ink, 1.);
}
