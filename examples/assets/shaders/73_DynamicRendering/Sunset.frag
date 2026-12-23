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

float hash(float n)
{
    return fract(sin(n * 127.1) * 43758.5453);
}

float terrain(float x)
{
    float s = 0.0;
    for (int j = 0; j < 6; ++j)
    {
        float cell = floor(x);
        float t = smoothstep(0.0, 1.0, fract(x));
        s += mix(hash(cell), hash(cell + 1.0), t) * exp2(-float(j));
        x = x * 2.11 + 43.0;
    }
    return s;
}

void main()
{
    float panel = pc.data.x;
    vec2 p = (uv - vec2(0.57, 0.39)) * vec2(pc.aspect, 1.0);
    float r = length(p);
    vec3 sky = mix(vec3(.035, .07, .24), vec3(1., .44, .30), smoothstep(-.42, .25, p.y));
    sky += vec3(.52, .22, .035) * exp(-4.3 * r);
    sky = mix(sky, vec3(1., .92, .66), 1. - smoothstep(.132, .135, r));
    for (int i = 0; i < 7; ++i)
    {
        float h = float(i) / 6.0;
        float ridge = terrain(p.x * (2. + h * 3.) + 271. * h + pc.time * (.02 + h * .065) + 4. * panel);
        float y = .20 + .45 * h - ridge * (.075 + pc.value * .10) - .20 * abs(p.x);
        vec3 shade = mix(vec3(.95, .41, .33), vec3(.015, .037, .115), pow(h, .82));
        shade *= .66 + .38 * exp(-2.1 * r);
        sky = mix(sky, shade, smoothstep(y - .0015, y + .0015, p.y));
    }
    if (panel == 1.)
    {
        sky = sky.bgr * vec3(.9, 1.22, .95);
    }
    if (panel == 2.)
    {
        sky = vec3(.6, .93, .86) * sky.gbr;
    }
    color = vec4(sky, 1);
}
