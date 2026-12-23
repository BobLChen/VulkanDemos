// NonSemantic.Shader.DebugInfo.100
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
layout (binding = 0) uniform samplerBuffer palette;

void main()
{
    vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
    float field = .5 + .5 * cos(length(p + vec2(.27, 0)) * 15. +
                                cos(length(p - vec2(.27, 0)) * 23.) * pc.value * 4. - pc.time);
    if (pc.mode == 2)
    {
        field = floor(field * 10.) / 10.;
    }
    vec4 c = texelFetch(palette, int(255. * field));
    if (pc.mode == 1)
    {
        c.rgb *= .35 + .65 * step(.46, fract(gl_FragCoord.y * .25));
    }
    color = c;
}
