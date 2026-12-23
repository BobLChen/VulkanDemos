#version 460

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

layout (binding = 0) uniform sampler2D page;

void main()
{
    ivec2 dims = textureSize(page, 0);
    vec2 q = vec2((1. - uv.x) * 2., uv.y);
    if (pc.mode == 1)
    {
        vec2 p = q - .5;
        float phase = abs(mod(atan(p.y, p.x) + pc.time * .23, .7854) - .3927);
        q = .5 + length(p) * vec2(cos(phase), sin(phase)) * (.55 + pc.value);
    }
    if (pc.mode == 2)
    {
        q.x += .075 * sin(q.y * 65. + pc.time * 3.);
    }
    ivec2 size = ivec2(dims.x / 2, dims.y);
    ivec2 loc = clamp(ivec2(fract(q) * vec2(size)), ivec2(0), size - 1);
    vec3 c = texelFetch(page, loc, 0).rgb;
    if (pc.mode == 2)
    {
        c *= .7 + .3 * sin(gl_FragCoord.y * 1.57);
    }
    color = vec4(c, 1.);
}
