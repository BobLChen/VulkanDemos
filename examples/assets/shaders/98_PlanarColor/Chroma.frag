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
layout (binding = 0) uniform sampler2D image;

void main()
{
    vec2 p = uv - .5;
    float a = .16 * sin(pc.time);
    p = mat2(cos(a), sin(a), -sin(a), cos(a)) * p;
    color = texture(image, .5 + p * (.46 + .82 * pc.value));
}
