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
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    float n = max(1., pc.data.w);
    float row = floor(uv.y * n);
    float mask = step(.07, fract(uv.y * n)) * step(.06, fract(uv.x * 28.));
    float ramp = step(uv.x, .27 + .67 * (row + 1.) / n);
    vec3 c = mix(vec3(.1, .53, .94), vec3(1, .54, .21), (row + 1.) / n);
    float sweep = pow(max(0., cos(uv.x * 7. - pc.time)), 8.);
    color = vec4(vec3(.02, .047, .09) + mask * c * (.15 + .74 * ramp + .12 * sweep), 1);
}
