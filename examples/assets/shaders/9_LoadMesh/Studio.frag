#version 450

layout(location = 0) in vec2 uv;
layout(location = 1) flat in int lesson;
layout(location = 0) out vec4 color;

float grid(vec2 p)
{
    vec2 line = abs(fract(p + 0.5) - 0.5) / max(fwidth(p), vec2(0.0001));
    return 1.0 - smoothstep(0.0, 1.1, min(line.x, line.y));
}

void main()
{
    vec2 p = (uv - 0.5) * vec2(abs(dFdy(uv.y) / dFdx(uv.x)), 1.0);
    bool inspect = lesson == 15 || lesson == 16 || lesson == 41 || lesson == 42 || lesson == 49;
    vec3 accent = lesson < 26 ? vec3(0.035, 0.19, 0.26) :
                  lesson < 39 ? vec3(0.19, 0.12, 0.28) : vec3(0.045, 0.16, 0.29);
    vec3 base = vec3(0.013, 0.030, 0.071);
    if (inspect) {
        base += 0.16 * accent * grid(p * 12.0);
    } else {
        // A soft pool of light above a receding grid. Keep the mesh silhouette clear.
        vec2 spot = p - vec2(0.09, -0.07);
        base += accent * (0.15 + 0.81 * exp(-3.5 * dot(spot, spot)));
        float z = max(0.001, p.y + 0.04);
        vec2 floorUV = vec2(p.x * 2.7, 1.85) / z;
        float floorMask = smoothstep(0.06, 0.41, z);
        base = mix(base, vec3(0.02, 0.045, 0.093) + accent * (0.15 + 0.42 * grid(floorUV)), floorMask);
        base += vec3(0.10, 0.19, 0.24) * exp(-abs(p.y - 0.23) * 16.0) * exp(-3.5 * p.x * p.x);
    }
    color = vec4(base * (1.0 - 0.35 * smoothstep(0.38, 1.15, length(p))), 1.0);
}
