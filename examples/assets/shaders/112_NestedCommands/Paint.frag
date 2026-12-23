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
    vec2 q = (uv - .5) * vec2(pc.aspect / 3., 1.);
    float d = length(q);
    float a = atan(q.y, q.x) + pc.time * .48;
    float petal = .17 + .04 * cos((5. + pc.data.x * 3.) * a);
    vec3 hue = .58 + .41 * cos(vec3(.3, 2.4, 4.8) + pc.data.x * 2.);
    vec3 c = hue * (.52 + .41 * cos(94. * (petal - d) + a * 3.));
    color = vec4(mix(vec3(.014, .028, .064), c, 1. - smoothstep(petal, petal + .08 * pc.value, d)), 1.);
}
