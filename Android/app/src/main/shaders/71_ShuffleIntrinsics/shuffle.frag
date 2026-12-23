#version 450
#extension GL_KHR_shader_subgroup_basic : require

layout(location = 0) in vec2 inUV0;
layout(location = 0) out vec4 outFragColor;
layout(binding = 0) uniform ParamBlock { vec4 type; } uboParam;

void main()
{
    uint lane = gl_SubgroupInvocationID;
    float span = float(max(1u, gl_SubgroupSize - 1u));
    vec3 color = vec3(inUV0, 0.0);
    int mode = int(uboParam.type.x);
    if (mode == 1) {
        color = vec3(float(lane) / span);
    } else if (mode == 2) {
        color = (lane & 1u) == 0u ? vec3(0.1, 0.15, 0.45) : vec3(0.0, 0.95, 0.8);
    } else if (mode == 3) {
        color = vec3(float(lane / 4u) / max(float(gl_SubgroupSize / 4u) - 1.0, 1.0), inUV0);
    } else if (mode == 4 && subgroupElect()) {
        color = vec3(1.0, 1.0, 0.0);
    }
    outFragColor = vec4(color, 1.0);
}
