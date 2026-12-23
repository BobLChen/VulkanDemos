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

layout (binding = 0, std430) readonly buffer Source
{
    uint original[];
};
layout (binding = 1, std430) readonly buffer Target
{
    uint decoded[];
};

float sampleAt(int index, bool destination)
{
    uint word = destination ? decoded[index / 4] : original[index / 4];
    return unpackUnorm4x8(word)[index % 4];
}

vec3 readFrame(ivec2 xy, bool destination)
{
    int pair = 256 * 144 + 256 * (xy.y / 2) + (xy.x & ~1);
    float y = 1.164 * (sampleAt(256 * xy.y + xy.x, destination) - 16. / 255.);
    float u = sampleAt(pair, destination) - .5;
    float v = sampleAt(pair + 1, destination) - .5;
    return vec3(y + 1.596 * v, y - .392 * u - .813 * v, y + 2.017 * u);
}

void main()
{
    ivec2 coord = clamp(ivec2(uv * vec2(256, 144)), ivec2(0), ivec2(255, 143));
    vec3 a = readFrame(coord, false), b = readFrame(coord, true);
    color = vec4(pc.mode == 0 ? a : pc.mode == 1 ? b : abs(a - b) * (8. + pc.value * 80.), 1);
}
