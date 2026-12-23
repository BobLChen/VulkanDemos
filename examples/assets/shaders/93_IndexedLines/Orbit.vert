#version 460

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) in float tone;
layout (location = 0) out vec3 paint;

void main()
{
    float t = float(gl_InstanceIndex) / 128.;
    float a = float(gl_VertexIndex) * 6.283185 / 128.;
    float r = .09 + .34 * t + .097 * pc.value * cos(a * 6. + t * 8. - pc.time);
    vec2 p = vec2(cos(a), sin(a)) * r;
    p.x += .19 * sin(t * 6. + pc.time * .6);
    gl_Position = vec4(p * 2. / vec2(pc.aspect, 1.), 0, 1);
    paint = .57 + .42 * cos(tone * 5.4 + vec3(2.3, 1.1, .18));
}
