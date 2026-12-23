#version 460
#extension GL_EXT_fragment_invocation_density : require

layout (location = 0) in vec2 uv;
layout (location = 0) out vec4 color;
layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;

void main()
{
    float rate = float(gl_FragSizeEXT.x * gl_FragSizeEXT.y);
    vec3 ink = rate <= 1. ? vec3(.14, .88, .66) : rate <= 4. ? vec3(.21, .49, .94) : vec3(.89, .43, .13);
    float wave = cos(length(uv - .5) * 950. - pc.time * 3.);
    color = vec4(ink * (.68 + .31 * wave), 1);
}
