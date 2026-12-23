#version 460
#extension GL_NV_ray_tracing : require

layout(location = 0) rayPayloadInNV vec3 hitValue;

hitAttributeNV vec2 attribs;

void main()
{
    hitValue = vec3(attribs, 1.0 - attribs.x - attribs.y);
}
