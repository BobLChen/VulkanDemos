#version 450

layout (binding = 1) uniform sampler2D diffuseMap;
layout (binding = 2) uniform sampler2D gradientMap;

layout (binding = 0) uniform ParticleParam 
{
	vec4 data0;
    vec4 data1;
} param;

layout (location = 0) in float inGradient;

layout (location = 0) out vec4 outFragColor;

void main ()
{
	vec4 diffuse  = texture(diffuseMap, gl_PointCoord);
    vec4 gradient = texture(gradientMap, vec2(inGradient, 0));
    vec3 dust = mix(vec3(1.0, 0.40, 0.10), vec3(0.035, 0.52, 1.0), smoothstep(0.15, 0.80, inGradient));
    diffuse.rgb *= dust * (0.22 + 0.55 * gradient.rgb) * param.data1.y;
    diffuse.a *= gradient.a;
	outFragColor  = diffuse;
}