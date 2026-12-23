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
    vec2 p = (uv - .5) * vec2(pc.aspect, 1);
    float r = length(p), angle = atan(p.y, p.x) - pc.time * (1. + pc.value * 4.);
    float turn = fract(angle / 6.2831853);
    vec3 base = pc.mode == 0 ? vec3(.34, .69, 1) : pc.mode == 1 ? vec3(.11, 1, .72) : vec3(1, .52, .22);
    float tick = step(.86, fract(turn * 60.)) * (1. - smoothstep(.0, .012, abs(r - .38)));
    float pointer = pow(turn, 5.) * exp(-(r - .31) * (r - .31) * 729.);
    vec2 k = vec2(r * cos(angle), r * sin(angle));
    float pulse = exp(-length(k - vec2(.31, 0)) * 51.);
    float bars = 0.;
    for (int i = 0; i < 13; ++i)
    {
        float x = (float(i) - 6.) * .029;
        float h = .03 + .075 * (.5 + .5 * sin(float(i) * 1.25 + pc.time * 8.));
        bars += step(abs(p.x - x), .009) * (1. - smoothstep(h, h + .004, abs(p.y)));
    }
    color = vec4(vec3(.018, .033, .073) + base * (tick + .82 * pointer + .67 * bars) + 1.4 * pulse, 1);
}
