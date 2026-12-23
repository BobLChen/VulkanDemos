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
    float z = 0.;
    for (int i = 1; i <= 5; ++i)
    {
        float n = float(i);
        p += .105 * sin(p.yx * (n + 2.) * 1.6 + vec2(.28, .41) * pc.time + n);
        z += sin(length(p) * n * 4. - pc.time * .36) / n;
    }
    vec3 c = .52 + .48 * cos(vec3(1., 2.5, 4.5) + z * (1. + pc.value * 2.));
    if (pc.mode == 2)
    {
        c *= .35 + .65 * smoothstep(.45, .49, abs(fract(z * 4.) - .5));
    }
    color = vec4(c, 1);
}
