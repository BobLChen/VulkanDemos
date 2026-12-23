#version 460

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) out float z;
layout (location = 1) out float stripe;

void main()
{
    const vec2 corners[6] = vec2[](vec2(0), vec2(1, 0), vec2(1), vec2(0), vec2(1), vec2(0, 1));
    vec2 p = corners[gl_VertexIndex];
    stripe = float(gl_InstanceIndex) / 28.;
    float x = p.x * 1.9 - .95;
    float y = (stripe + p.y * .026) * 1.7 - .83;
    z = x * 1.43 + .27 * sin(stripe * 13. + pc.time) + pc.value - .34;
    gl_Position = vec4(x, y, z, 1.);
}
