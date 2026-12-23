#version 460
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (buffer_reference) buffer Node;
layout (buffer_reference, scalar, buffer_reference_align = 8) readonly buffer Node
{
    vec3 shade;
    float phase;
    Node next;
};
layout (push_constant, scalar) uniform Scene
{
    float t;
    float aspect;
    int mode;
    float value;
    Node head;
} pc;
layout (location = 0) out vec2 uv;
layout (location = 1) out vec3 pigment;

void main()
{
    Node cursor = pc.head;
    for (int i = 0; i < gl_InstanceIndex; ++i)
    {
        cursor = cursor.next;
    }
    float f = cursor.phase;
    float a = f * 6.2831853 + pc.t * .36;
    vec2 pos = vec2(.68, .36) * vec2(cos(a), sin(a)) * (.76 + .24 * cos(7. * a + pc.t));
    if (pc.mode == 1)
    {
        pos = vec2(.43 * cos(a), .27 * sin(a)) + vec2(.19 * cos(9. * a), .13 * sin(9. * a));
    }
    if (pc.mode == 2)
    {
        pos = vec2((f - .5) * 1.32, .31 * sin(a * 2. + pc.t));
    }
    const vec2 q[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(-1, 1), vec2(1, -1), vec2(1, 1));
    uv = q[gl_VertexIndex];
    pigment = cursor.shade;
    gl_Position = vec4((pos + uv * (.032 + .015 * cos(5. * a))) * 2. / vec2(pc.aspect, 1.), 0., 1.);
}
