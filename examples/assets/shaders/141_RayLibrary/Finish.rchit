#version 460
#extension GL_EXT_ray_tracing : require
#extension GL_EXT_ray_tracing_position_fetch : require

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) rayPayloadInEXT vec4 payload;
hitAttributeEXT vec2 weights;

void main()
{
    vec3 a = gl_HitTriangleVertexPositionsEXT[0];
    vec3 b = gl_HitTriangleVertexPositionsEXT[1];
    vec3 c = gl_HitTriangleVertexPositionsEXT[2];
    vec3 n = normalize(transpose(mat3(gl_WorldToObjectEXT)) * cross(c - a, b - a));
    vec3 v = -gl_WorldRayDirectionEXT;
    n = faceforward(n, -v, n);
    vec3 sun = normalize(vec3(-.74, .87, .34));
    vec3 base = pc.mode == 1 ? vec3(1., .57, .1) : vec3(.14, .85, .62);
    float edge = min(min(weights.x, weights.y), 1. - weights.x - weights.y);
    vec3 rgb = base * (.28 + .72 * max(0., dot(n, sun))) + .38 * pow(1. - dot(v, n), 3.);
    rgb += .59 * pow(max(0., dot(normalize(sun + v), n)), 36.);
    if (pc.mode == 2)
    {
        rgb = vec3(.07, .13, .28) + vec3(.25, .8, 1.) * exp(-abs(edge) * 27.);
    }
    payload = vec4(rgb, 1);
}
