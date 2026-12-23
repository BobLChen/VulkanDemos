#version 460

layout (location = 0) in float z;
layout (location = 1) in float stripe;
layout (location = 0) out vec4 color;

void main()
{
    vec3 rgb = z < 0. ? vec3(.9, .32, .22) : z > 1. ? vec3(.54, .39, .98) : vec3(.14, .81, .75);
    color = vec4(rgb * (.71 + .29 * cos(stripe * 18. + z * 6.)), 1);
}
