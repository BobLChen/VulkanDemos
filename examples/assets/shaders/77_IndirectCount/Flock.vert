#version 460
#extension GL_GOOGLE_include_directive : require
#include "Orbit.glsl"

layout (location = 0) out vec3 pigment;

void main()
{
    vec2 p = positionOf(gl_InstanceIndex);
    vec2 tangent = normalize(vec2(-p.y * 1.6, p.x * .6));
    vec2 q = gl_VertexIndex == 0
                 ? tangent * .014
                 : -.007 * tangent + vec2(-tangent.y, tangent.x) * (.005 * float(2 * gl_VertexIndex - 3));
    gl_Position = vec4((p + q) * 2. / vec2(pc.aspect, 1), 0, 1);
    pigment = mix(vec3(1., .41, .19), vec3(.14, .85, .99), smoothstep(.13, .51, length(p)));
    pigment *= .68 + .32 * cos(float(gl_DrawID) * .58);
}
