#version 450 core

#extension GL_NV_shader_sm_builtins : require
#extension GL_ARB_shader_ballot : require
#extension GL_ARB_shader_group_vote : require

layout (location = 0) in vec2 inUV0;

layout (location = 0) out vec4 outFragColor;

layout (binding = 0) uniform ParamBlock 
{
    vec4 type;
} uboParam;

vec3 idColor(float t)
{
    return mix(mix(vec3(0.045, 0.087, 0.23), vec3(0.015, 0.85, 0.83), smoothstep(0.0, 0.52, t)),
               vec3(1.0, 0.55, 0.16), smoothstep(0.52, 1.0, t));
}

void main() 
{
    outFragColor = vec4(0.0, 0.0, 0.0, 0.0);

    int type = int(uboParam.type.x);

    if (type == 0)
    {
        outFragColor = vec4(inUV0.x, inUV0.y, 0, 1);
    }
    else if (type == 1)
    {
        float s = float(gl_SubGroupInvocationARB) / float(max(gl_SubGroupSizeARB - 1u, 1u));
        outFragColor = vec4(idColor(s), 1.0);
    }
    else if (type == 2)
    {
        float s = float(gl_WarpIDNV) / float(max(gl_WarpsPerSMNV - 1u, 1u));
        outFragColor = vec4(idColor(s), 1.0);
    }
    else if (type == 3)
    {
        float s = float(gl_SMIDNV) / float(max(gl_SMCountNV - 1u, 1u));
        outFragColor = vec4(idColor(s), 1.0);
    }
    else if (type == 4)
    {
        uint firstLaneId = readFirstInvocationARB(gl_SubGroupInvocationARB);

        if (firstLaneId == gl_SubGroupInvocationARB)
        {
            outFragColor = vec4(1, 1, 0, 1);
        }
        else
        {
            outFragColor = vec4(inUV0.x, inUV0.y, 0, 1);
        }
    }

    // Keep the pixel-resolution measurement above a one-swatch-per-lane key.
    if (int(uboParam.type.x) == 1 && inUV0.y > 0.87) {
        float x = inUV0.x * float(gl_SubGroupSizeARB);
        float slot = floor(x) / max(float(gl_SubGroupSizeARB) - 1.0, 1.0);
        float pad = min(fract(x), 1.0 - fract(x));
        bool inside = inUV0.y > 0.89 && inUV0.y < 0.98 && pad > 0.045;
        outFragColor = vec4(inside ? idColor(slot) : vec3(0.014, 0.03, 0.069), 1.0);
    }
}
