#version 450

layout (location = 0) in vec3 inColor;
layout (location = 1) flat in int grid;
layout (location = 0) out vec4 outFragColor;

vec3 chart(vec2 uv)
{
    float aspect = abs(dFdy(uv.y) / dFdx(uv.x));
    vec2 p = (uv - 0.5) * vec2(aspect, 1.0);
    float r = length(p);
    vec2 q = p * 16.0;
    vec2 ticks = abs(fract(q + 0.5) - 0.5) / fwidth(q);
    float lines = 1.0 - smoothstep(0.0, 1.0, min(ticks.x, ticks.y));
    float dots = 1.0 - smoothstep(0.45, 1.2, length(ticks));
    vec3 tint = 0.56 + 0.42 * cos(vec3(2.0, 0.0, 4.4) + float(grid) * 1.22);
    float ring = 1.0 - smoothstep(0.0, 0.002, abs(r - 0.467));
    float tick = step(0.91, fract(atan(p.y, p.x) * 15.2789 + 0.5));
    ring += tick * (1.0 - smoothstep(0.003, 0.005, abs(r - 0.454)));
    return vec3(0.015, 0.032, 0.076) + vec3(0.11, 0.27, 0.38) * (0.22 * lines + 0.48 * dots)
         + tint * (0.16 * exp(-5.0 * r*r) + 0.32 * ring);
}

void main()
{
    if (grid != 0) {
        outFragColor = vec4(chart(inColor.xy), 1.0);
        return;
    }
    // Unit RGB vertex attributes double as perspective-correct barycentric weights.
    vec3 weights = inColor / max(fwidth(inColor), vec3(0.00001));
    float edge = min(min(weights.x, weights.y), weights.z);
    vec3 ink = mat3(vec3(1.0, 0.40, 0.21), vec3(0.05, 0.94, 0.84), vec3(0.30, 0.28, 1.0)) * inColor;
    outFragColor = vec4(mix(vec3(0.94, 1.0, 1.0), ink, smoothstep(0.25, 1.65, edge)), 1.0);
}
