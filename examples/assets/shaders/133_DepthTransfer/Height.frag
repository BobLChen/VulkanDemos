#version 460

layout (location = 0) in vec2 uv;
layout (location = 0) out float height;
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
    float h = .5 + .21 * cos(14. * length(p + vec2(.28, 0)) - pc.time);
    h += .15 * sin(18. * length(p - vec2(.31, .12)) + pc.time * .74);
    height = h + .1 * sin(13. * p.x + sin(p.y * 8.));
}
