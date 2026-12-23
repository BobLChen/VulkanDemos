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

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    vec2 g = abs(fract(p * 18.) - .5);
    vec3 c = vec3(.02, .04, .078) + vec3(.02, .035, .054) * step(.482, max(g.x, g.y));
    for (int i = 0; i < 3; i++)
    {
        float y = p.y + .21 * (float(i) - 1.);
        float x = fract(p.x * 2. - pc.time * .4 + .1 * float(i)) - .5;
        y -= .16 * sin(x * 36.) * exp(-185. * x * x);
        vec3 ink = i == pc.mode ? vec3(.17, .91, .64) : vec3(.19, .35, .61);
        c += ink * (.23 * exp(-abs(y) * 47.) + exp(-abs(y) * 277.));
    }
    color = vec4(c, 1.);
}
