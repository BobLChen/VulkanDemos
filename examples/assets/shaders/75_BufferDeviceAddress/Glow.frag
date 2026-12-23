#version 460

layout (location = 0) in vec2 uv;
layout (location = 1) in vec3 pigment;
layout (location = 0) out vec4 color;

void main()
{
    float r = dot(uv, uv);
    if (r > 1.)
    {
        discard;
    }
    vec3 n = vec3(uv, sqrt(1. - r));
    float key = max(dot(n, normalize(vec3(-.4, -.6, .8))), 0.);
    color = vec4(pigment * (.28 + .72 * key) + pow(key, 18.) * .45 + pow(r, 5.) * .24, 1);
}
