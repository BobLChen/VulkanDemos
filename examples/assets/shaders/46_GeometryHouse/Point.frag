#version 450

layout(location = 0) in vec2 local;
layout(location = 1) flat in int house;
layout(location = 0) out vec4 outFragColor;

bool box(vec2 p, vec2 halfSize)
{
    return all(lessThan(abs(p), halfSize));
}

void main()
{
    const vec3 walls[4] = vec3[](vec3(0.10, 0.71, 0.68), vec3(0.96, 0.55, 0.30),
                                 vec3(0.41, 0.48, 0.91), vec3(0.95, 0.72, 0.34));
    vec3 ink = vec3(0.045, 0.094, 0.18);
    vec3 facade = walls[house % 4];
    vec3 light = vec3(1.0, 0.88, 0.53);
    vec2 p = local;
    vec3 color = facade * (0.89 + 0.08 * p.y + 0.04 * step(0.14, fract(p.y * 6.0)));
    if (p.y > 0.42) {
        color = mix(ink, facade * 0.6, step(0.53, p.y));
        if (abs(p.x) + p.y > 1.34) color = ink;
        float attic = length(p - vec2(0.0, 0.85));
        if (attic < 0.21) color = attic < 0.14 ? light : ink;
    }
    vec2 pane = vec2(abs(p.x) - 0.62, p.y + 0.11);
    if (box(pane, vec2(0.235, 0.31))) color = ink;
    if (box(pane, vec2(0.173, 0.25)) && min(abs(pane.x), abs(pane.y)) > 0.021) color = light;
    if (box(p + vec2(0.0, 0.65), vec2(0.24, 0.44))) color = ink;
    if (length(p + vec2(0.14, 0.63)) < 0.043) color = light;
    if (p.y < -0.89 || (abs(p.x) > 0.93 && p.y < 0.5)) color = ink;
    outFragColor = vec4(color, 1.0);
}
