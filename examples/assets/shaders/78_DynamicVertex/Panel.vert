#version 460

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) in vec2 point;
layout (location = 1) in float tone;
layout (location = 0) flat out vec3 paint;
layout (location = 1) out vec2 local;

void main()
{
    vec2 cell = vec2(gl_InstanceIndex % 12, gl_InstanceIndex / 12);
    float a = .8 * cell.x + .45 * cell.y + pc.time;
    float d = .52 + pc.value * .35 + .12 * sin(a);
    gl_Position = vec4((cell + .5 + point * .49 * d) / vec2(6, 4) - 1, 0, 1);
    paint = .54 + .43 * cos(a * .46 + tone * .84 + vec3(.12, 2.1, 3.4));
    local = point;
}
