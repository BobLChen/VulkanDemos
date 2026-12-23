#version 460
#extension GL_NV_ray_tracing : require

layout(location = 0) rayPayloadInNV vec3 hitValue;

void main()
{
    hitValue = mix(vec3(0.022, 0.033, 0.091), vec3(0.084, 0.22, 0.33), smoothstep(-0.35, 0.38, gl_WorldRayDirectionNV.y));
}