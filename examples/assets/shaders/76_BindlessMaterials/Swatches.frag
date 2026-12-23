#version 460
#extension GL_EXT_nonuniform_qualifier : require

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

layout (binding = 0) uniform sampler2D maps[];

void main()
{
    vec2 grid = (uv - .5) * vec2(pc.aspect, 1.) * 5.;
    ivec2 cell = ivec2(floor(grid));
    vec2 p = fract(grid) * 2. - 1.;
    vec3 rgb = vec3(.024, .047, .083);
    float radius = dot(p, p);
    int id = (cell.x + cell.y * 5 + 384) % 8;
    if (pc.mode == 2)
    {
        id = (id + int(uv.x * 128.) + int(uv.y * 128.)) % 8;
    }
    if (radius < .76)
    {
        vec3 n = normalize(vec3(p, sqrt(.76 - radius)));
        vec2 tc = asin(clamp(n.xy, -1., 1.)) / 3.14159 + .5 + vec2(.1 * pc.time, 0.);
        vec3 base = textureLod(maps[nonuniformEXT(id)], tc, 0.).rgb;
        float d = max(dot(n, normalize(vec3(-.35, -.53, .8))), 0.);
        float fresnel = pow(1. - n.z, 2.);
        rgb = base * (.26 + .76 * d) + vec3(.3, .56, .88) * fresnel;
        if (pc.mode != 0)
        {
            rgb += .64 * pow(d, 22.);
        }
    }
    color = vec4(rgb, 1.);
}
