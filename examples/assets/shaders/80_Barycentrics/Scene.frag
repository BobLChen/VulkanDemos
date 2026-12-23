#version 460
#extension GL_EXT_fragment_shader_barycentric : require

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) pervertexEXT in vec3 tint[];
layout (location = 0) out vec4 color;

void main()
{
    vec3 b = gl_BaryCoordNoPerspEXT;
    vec3 distancePx = b / max(fwidth(b), vec3(.00001));
    float edge =
        1. - smoothstep(.2, 1.1 + pc.value * 3., min(distancePx.x, min(distancePx.y, distancePx.z)));
    vec3 face = tint[0] * b.x + tint[1] * b.y + tint[2] * b.z;
    vec3 albedo = mix(face, tint[2], .66);
    if (pc.mode == 1)
    {
        albedo = vec3(.008, .025, .067);
    }
    if (pc.mode == 2)
    {
        albedo = b;
    }
    color = vec4(mix(albedo, vec3(.92, .93, .89), edge), 1);
}
