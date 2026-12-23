#version 450
#extension GL_KHR_shader_subgroup_basic : require

layout(location = 0) in vec2 inUV0;
layout(location = 0) out vec4 outFragColor;
layout(binding = 0) uniform ParamBlock { vec4 type; } uboParam;

vec3 idColor(float t)
{
    return mix(mix(vec3(0.045, 0.087, 0.23), vec3(0.015, 0.85, 0.83), smoothstep(0.0, 0.52, t)),
               vec3(1.0, 0.55, 0.16), smoothstep(0.52, 1.0, t));
}

void main()
{
    uint lane = gl_SubgroupInvocationID;
    float span = float(max(1u, gl_SubgroupSize - 1u));
    vec3 color = vec3(inUV0, 0.0);
    int mode = int(uboParam.type.x);
    if (mode == 1) {
        color = idColor(float(lane) / span);
    } else if (mode == 2) {
        color = (lane & 1u) == 0u ? vec3(0.1, 0.15, 0.45) : vec3(0.0, 0.95, 0.8);
    } else if (mode == 3) {
        color = vec3(float(lane / 4u) / max(float(gl_SubgroupSize / 4u) - 1.0, 1.0), inUV0);
    } else if (mode == 4 && subgroupElect()) {
        color = vec3(1.0, 1.0, 0.0);
    }
    outFragColor = vec4(color, 1.0);

    // Keep the pixel-resolution measurement above a one-swatch-per-lane key.
    if (int(uboParam.type.x) == 1 && inUV0.y > 0.87) {
        float x = inUV0.x * float(gl_SubgroupSize);
        float slot = floor(x) / max(float(gl_SubgroupSize) - 1.0, 1.0);
        float pad = min(fract(x), 1.0 - fract(x));
        bool inside = inUV0.y > 0.89 && inUV0.y < 0.98 && pad > 0.045;
        outFragColor = vec4(inside ? idColor(slot) : vec3(0.014, 0.03, 0.069), 1.0);
    }
}
