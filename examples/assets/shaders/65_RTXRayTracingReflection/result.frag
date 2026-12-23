#version 450

layout (binding = 1) uniform sampler2D diffuseMap;

layout (location = 0) in vec2 inUV0;

layout (location = 0) out vec4 outFragColor;

void main() 
{
	outFragColor = texture(diffuseMap, inUV0);
    // Shade the display only. Never feed the vignette back into the estimator.
    float edge = smoothstep(0.19, 0.73, length(inUV0 - 0.5));
    outFragColor.rgb *= mix(vec3(1.0), vec3(0.64, 0.74, 0.84), edge);
}
