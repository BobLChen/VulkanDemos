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
    vec2 p = uv;
    float lane = floor(p.y * 4.);
    vec2 q = vec2(p.x, fract(p.y * 4.));
    vec3 tint = .56 + .44 * cos(vec3(3.6, 1.3, 0.) + .8 * lane);
    float pulse = fract(q.x - pc.time * (.32 + .04 * lane));
    float mask = (1. - smoothstep(.26, .28, abs(q.y - .5))) * step(.105, q.x) * step(q.x, .895);
    mask *= .22 + .78 * step(.09, fract(q.x * 28.));
    vec3 band = lane < pc.data.x ? tint * (.45 + .55 * pulse) : vec3(.083, .125, .18);
    color = vec4(vec3(.014, .026, .058) + band * mask, 1);
}
