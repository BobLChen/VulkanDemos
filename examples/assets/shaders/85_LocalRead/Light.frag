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
layout (input_attachment_index = 0, binding = 0) uniform subpassInput geometry;

void main()
{
    vec4 packedNormal = subpassLoad(geometry);
    vec3 n = packedNormal.xyz * 2. - 1.;
    vec3 l = normalize(vec3(cos(pc.time), -.9, sin(pc.time) * .5 + .7));
    vec3 base = mix(vec3(.08, .78, .78), vec3(.98, .36, .12), uv.x);
    vec3 c =
        base * (.2 + max(0., dot(n, l))) + pow(max(0., dot(n, normalize(l + vec3(0, 0, 1)))), 32.) * .65;
    if (pc.mode == 1)
    {
        c = packedNormal.xyz;
    }
    if (pc.mode == 2)
    {
        c = base * (.25 + .75 * step(.62, fract(n.z * (4. + pc.value * 9.))));
    }
    color = vec4(mix(vec3(.015, .026, .065), c, packedNormal.a), 1.);
}
