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

layout (binding = 0, std430) readonly buffer Frames
{
    uint data[];
};
layout (binding = 1, std430) readonly buffer Motion
{
    uint flow[];
};

void main()
{
    ivec2 xy = ivec2(uv * vec2(512, 288));
    int index = xy.y * 512 + xy.x + (pc.mode == 1 ? 512 * 288 : 0);
    float y = unpackUnorm4x8(data[index / 4])[index % 4];
    vec3 c = y * vec3(.85, .95, 1.);
    if (pc.mode == 2)
    {
        uint packed = flow[(xy.y / 4) * 128 + xy.x / 4];
        vec2 v = vec2(bitfieldExtract(int(packed), 0, 16), bitfieldExtract(int(packed), 16, 16)) / 32.;
        vec2 p = fract(vec2(xy) / 24.) - .5;
        vec2 d = v / max(.01, length(v));
        p = vec2(dot(d, p), dot(vec2(-d.y, d.x), p));
        float len = min(.4, length(v) * .032);
        float shaft = max(abs(p.y) - .038, abs(p.x) - len);
        float tip = max(abs(abs(p.y) - (len - p.x)) - .055, abs(p.y) - .17);
        c = vec3(.08, .24, .37) * (.5 + y) + vec3(.03, .29, .21) * min(length(v) / 8., 1.);
        if (min(shaft, tip) < 0.)
        {
            c = vec3(1, .82, .31);
        }
    }
    color = vec4(c, 1.);
}
