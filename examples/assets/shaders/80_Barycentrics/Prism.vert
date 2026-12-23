#version 460

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) out vec3 tint;

void main()
{
    const vec2 quad[6] = vec2[](vec2(0), vec2(1, 0), vec2(1), vec2(0), vec2(1), vec2(0, 1));
    vec2 q = vec2(gl_InstanceIndex % 16, gl_InstanceIndex / 16) + quad[gl_VertexIndex];
    vec2 p = q / vec2(8, 4.5) - 1.;
    p += .05 * vec2(cos(q.y * 1.25 + pc.time), sin(q.x + q.y * .75 + pc.time));
    gl_Position = vec4(p * 1.08, 0, 1);
    tint = .51 + .45 * cos(vec3(.4, 2.5, 3.9) + q.x * .27 + q.y * .52 + pc.time * .3);
}
