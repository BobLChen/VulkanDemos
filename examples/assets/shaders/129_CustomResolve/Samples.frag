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
    float s = float(gl_SampleID);
    float ink = sin(32. * length(p - vec2(.023 * s, 0)) + .75 * s - 3. * pc.time + 4. * p.y);
    float blend = smoothstep(.15, .97, ink);
    vec3 c = .6 + .4 * cos(s * 1.7 + vec3(.1, 2.3, 4.1) + uv.x * 4.);
    color = vec4(mix(vec3(.02, .03, .085), c, blend), 1.);
}
