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

layout (binding = 0) uniform sampler2D depths;

void main()
{
    float d = texture(depths, uv).r;
    vec2 slope = vec2(dFdx(d), dFdy(d));
    vec3 c = mix(vec3(.04, .07, .16), vec3(.08, .83, .72), smoothstep(.12, .7, d));
    c = mix(c, vec3(1, .76, .31), smoothstep(.57, .9, d));
    float contour = abs(fract(d * (9. + pc.value * 9.)) - .5);
    if (pc.mode == 1)
    {
        c *= .15 + .85 * smoothstep(.02, .09, contour);
    }
    if (pc.mode == 2)
    {
        c = .5 + .5 * normalize(vec3(180. * slope, 1.));
    }
    color = vec4(c, 1);
}
