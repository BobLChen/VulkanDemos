#version 460
#extension GL_NV_ray_tracing : require

layout(location = 0) rayPayloadInNV vec3 hitValue;

hitAttributeNV vec2 attribs;

vec3 styleHit(vec3 weights)
{
    vec3 c = weights.x * vec3(1.0, 0.38, 0.19) +
             weights.y * vec3(0.17, 0.94, 0.83) +
             weights.z * vec3(0.32, 0.35, 1.0);
    float edge = min(weights.x, min(weights.y, weights.z));
    return mix(vec3(0.88, 0.95, 1.0), c, smoothstep(0.003, 0.007, edge));
}

void main()
{
    hitValue = styleHit(vec3(attribs, 1.0 - attribs.x - attribs.y));
}
