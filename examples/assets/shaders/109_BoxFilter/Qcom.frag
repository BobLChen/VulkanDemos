#version 460
#extension GL_QCOM_image_processing : require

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
    float size = pc.mode == 0 ? 1. : (pc.mode == 1 ? 4. : 8.);
    vec2 q = .5 + (uv - .5) * (.22 + .77 * pc.value) + vec2(.02 * sin(pc.time), 0.);
    color = textureBoxFilterQCOM(pattern, q, vec2(size));
}
