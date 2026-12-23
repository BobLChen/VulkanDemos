#version 460

layout (location = 0) in float z;
layout (location = 1) in float stripe;
layout (location = 0) out vec4 color;

void main()
{
    vec3 c = .54 + .44 * cos(stripe * 9. + vec3(.8, 2.7, 4.3) + z * 1.21);
    color = vec4(c * (.42 + .58 * fract(3. * z)), 1.);
}
