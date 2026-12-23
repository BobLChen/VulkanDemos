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
    vec2 p = (uv - vec2(.1, .21)) / vec2(.80, .58);
    vec3 ink = vec3(.016, .032, .073);
    if (all(greaterThanEqual(p, vec2(0))) && all(lessThan(p, vec2(1))))
    {
        int row = int(3. * p.y);
        vec3 c = row == 0 ? vec3(.09, .83, .69) : row == 1 ? vec3(1., .55, .21) : vec3(.35, .57, 1.);
        float mask = step(abs(fract(3. * p.y) - .5), .32) * step(.095, fract(48. * p.x));
        ink += mask * c * (.16 + .84 * step(p.x, pc.data[row]));
    }
    color = vec4(ink, 1.);
}
