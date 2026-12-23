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
    vec2 p = uv - .5;
    p.x += pc.mode == 0 ? 0. : pc.mode == 1 ? -.19 : .19;
    float r = p.x * p.x + p.y * p.y * .32;
    vec3 c = r < .02 ? vec3(.14, .88, .66) : r < .058 ? vec3(.21, .49, .94) : vec3(.89, .43, .13);
    color = vec4(c * (.68 + .31 * cos(length(uv - .5) * 950. - pc.time * 3.)), 1.);
}
