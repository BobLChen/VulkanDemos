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
layout (binding = 0) uniform sampler2D gradientMap;

void main()
{
    vec2 p = uv - .5;
    vec2 q = .5 + p * (1. + .11 * sin(17. * length(p) - pc.time));
    vec3 c = texture(gradientMap, clamp(q, .01, .99)).rgb;
    color = vec4(c * (.35 + pc.value), 1.);
}
