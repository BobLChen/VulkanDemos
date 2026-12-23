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
layout (binding = 0) uniform sampler2D pattern;

void main()
{
    int size = pc.mode == 0 ? 1 : (pc.mode == 1 ? 4 : 8);
    vec2 q = .5 + (uv - .5) * (.22 + .77 * pc.value) + vec2(.02 * sin(pc.time), 0.);
    ivec2 start = ivec2(floor(q * 256.)) - size / 2;
    vec3 sum = vec3(0.);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            sum += texelFetch(pattern, clamp(start + ivec2(x, y), ivec2(0), ivec2(255)), 0).rgb;
        }
    }
    color = vec4(sum / float(size * size), 1.);
}
