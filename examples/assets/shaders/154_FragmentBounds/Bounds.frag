#version 460
#extension GL_EXT_shader_atomic_float2 : require
#extension GL_EXT_spirv_intrinsics : require

spirv_execution_mode(extensions = ["SPV_AMD_shader_early_and_late_fragment_tests"], 5017);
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

layout (std430, binding = 0) buffer Range
{
    float lowest;
    float highest;
};

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    if (pc.mode == 1)
    {
        p.x /= 1.62;
    }
    float d = pc.mode == 2 ? dot(abs(p), vec2(1.)) : length(p);
    if (d > .34)
    {
        discard;
    }
    atomicMin(lowest, uv.x);
    atomicMax(highest, uv.x);
    float t = .5 + .5 * sin(d * 105. - pc.time * 4. + sin(31. * p.y));
    vec3 c = mix(vec3(.13, .42, .87), vec3(.08, .93, .72), t);
    color = vec4(mix(c, vec3(.98, .73, .27), smoothstep(.31, .34, d)), 1);
}
