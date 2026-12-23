#version 450

layout (binding = 0) uniform ParamBlock 
{
	vec4 count;
} uboParam;

layout (binding = 1) uniform sampler2D diffuseMap;

layout (location = 0) in vec2 inUV0;

layout (location = 0) out vec4 outFragColor;

void main() 
{
	vec3 linearColor = texture(diffuseMap, inUV0).rgb / max(uboParam.count.y, 1.0);
	outFragColor = vec4(pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}