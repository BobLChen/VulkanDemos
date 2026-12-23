#version 450

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec3 inNormal;
layout (binding = 1) uniform sampler2D opaqueDepth;

layout (binding = 2) uniform sampler2D peelMap;

layout (binding = 3) uniform ParamBlock 
{
    vec4 layer;
} uboParam;

layout (location = 0) out vec4 outFragColor;

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    float depth = gl_FragCoord.z;
    if (depth >= texelFetch(opaqueDepth, pixel, 0).r) discard;
    if (uboParam.layer.x >= 1.0 && depth <= texelFetch(peelMap, pixel, 0).r + uboParam.layer.y) discard;

    float facing = abs(normalize(inNormal).z);
    vec3 tint = mix(vec3(0.09, 0.93, 0.94), vec3(0.73, 0.38, 1.0), uboParam.layer.x / 4.0);
    outFragColor = vec4(tint * (1.2 - 0.62 * facing) + 0.18 * pow(1.0 - facing, 3.0), 0.4);
}
