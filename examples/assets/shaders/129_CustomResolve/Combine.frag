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

layout (input_attachment_index = 0, binding = 0) uniform subpassInputMS samples;

void main()
{
    vec3 total = vec3(0), lo = vec3(1), hi = vec3(0);
    for (int i = 0; i < 4; i++)
    {
        vec3 c = subpassLoad(samples, i).rgb;
        total += c;
        lo = min(lo, c);
        hi = max(hi, c);
    }
    vec3 v = pc.mode == 0 ? .25 * total : pc.mode == 1 ? hi : hi - lo;
    color = vec4(v * (.75 + .5 * pc.value) + .04 * uv.x, 1);
}
