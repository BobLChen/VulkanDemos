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

layout (binding = 0, std430) readonly buffer Decoded
{
    uint words[];
};

void main()
{
    float u = uv.x + .13 * sin(7. * uv.y + pc.time);
    int ix = int(fract(u) * 32.) + 32 * min(128, int(uv.y * 129.));
    float code = unpackUnorm4x8(words[ix / 4])[ix % 4] * 255. / 139.;
    vec3 c = mix(vec3(.08, .16, .43), vec3(.13, .88, .72), code);
    c = mix(c, vec3(1., .64, .2), smoothstep(.73, .97, code));
    color = vec4(c * (.64 + .36 * step(.065, fract(32. * u))), 1.);
}
