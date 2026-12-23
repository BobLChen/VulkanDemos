#version 460

layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;
layout (location = 0) out vec3 hue;

void main()
{
    float i = float(gl_DrawID);
    float j = float((gl_VertexIndex % 120) / 3);
    vec2 p = vec2((j + .5) * 2. / (24. + mod(i, 5.) * 4.) - 1.,
        (i + .5) * 1.68 / (8. + floor(pc.value * 24.)) - .84);
    p.y += .083 * sin(p.x * 6. + i * .28 + pc.time);
    float a = float(gl_VertexIndex % 3) * 2.094395 + p.x * 2.8 + i * .37 + pc.time;
    gl_Position = vec4(p + vec2(.027 * cos(a), .043 * sin(a)), 0, 1);
    hue = .56 + .43 * cos(vec3(1.2, 3.2, 5.) + i * .18 + p.x * 2.);
}
