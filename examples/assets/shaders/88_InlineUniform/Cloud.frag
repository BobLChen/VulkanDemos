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
layout (binding = 0) uniform Gradient
{
    vec4 dark;
    vec4 light;
};

void main()
{
    vec2 p = uv * vec2(8, 5);
    float z = p.y;
    for (int i = 1; i < 6; ++i)
    {
        float f = float(i);
        z += sin(p.x * f + z + pc.time * .35) * pc.value / f;
    }
    vec3 c = mix(dark.rgb, light.rgb, smoothstep(0., 5., z));
    float d = length((uv - vec2(.73, .4)) * vec2(pc.aspect, 1.));
    c = mix(c, vec3(1, .96, .8), 1. - smoothstep(.106, .11, d));
    color = vec4(mix(c, c * .31, smoothstep(3.9, 3.94, z)), 1);
}
