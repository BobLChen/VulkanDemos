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

layout (binding = 0) uniform samplerCube smoothCube;
layout (binding = 1) uniform samplerCube sharpCube;

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.) * 2.28;
    float r2 = dot(p, p);
    vec3 n = vec3(p, sqrt(max(0., 1. - r2)));
    vec3 d = reflect(vec3(0, 0, -1), n);
    float a = pc.time * .35 + pc.value * 4.;
    d.xz = mat2(cos(a), -sin(a), sin(a), cos(a)) * d.xz;
    vec3 aa = textureLod(smoothCube, d, 0).rgb;
    vec3 bb = textureLod(sharpCube, d, 0).rgb;
    vec3 c = pc.mode == 0 ? aa : pc.mode == 1 ? bb : abs(aa - bb) * 2.5;
    c *= .72 + .28 * n.z;
    vec3 bg = vec3(.024, .038, .085) + .08 * exp(-abs(r2 - 1.) * 9.);
    color = vec4(mix(c, bg, smoothstep(.995, 1.005, r2)), 1);
}
