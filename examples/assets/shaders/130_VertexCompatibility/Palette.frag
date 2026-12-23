#version 460

layout (location = 0) in vec3 data;
layout (location = 0) out vec4 color;
layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;

void main()
{
    vec2 p = (data.xy - .5) * vec2(1, 1.6);
    vec3 ink = .56 + .44 * cos(6. * data.z + vec3(0, 2.1, 4.2) + .8 * p.y);
    float distanceToWave = abs(p.y - .33 * sin(6. * p.x + pc.time + 4. * data.z));
    float contour = sin(distanceToWave * 45.);
    float edge = smoothstep(.47, .5, max(abs(data.x - .5), abs(data.y - .5)));
    color = vec4(
        mix(ink * (.58 + .32 * contour) + .17 * exp(-distanceToWave * 12.), vec3(.06, .09, .15), edge), 1);
}
