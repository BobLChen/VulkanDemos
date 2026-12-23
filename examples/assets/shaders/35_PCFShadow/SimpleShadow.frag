#version 450

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec3 inShadowCoord;

layout (binding = 1) uniform LightMVPBlock 
{
	mat4 modelMatrix;
	mat4 viewMatrix;
	mat4 projectionMatrix;
	vec4 direction;
} lightMVP;

layout (binding = 3) uniform ShadowParamBlock 
{
	vec4 bias;
} shadowParam;

layout (binding  = 2) uniform sampler2D shadowMap;

layout (location = 0) out vec4 outFragColor;

void main() 
{
    vec4 diffuse  = vec4(1.0, 1.0, 1.0, 1.0);
    vec3 lightDir = normalize(lightMVP.direction.xyz);
    
    diffuse.xyz   = dot(lightDir, inNormal) * diffuse.xyz; 
    outFragColor  = diffuse;

    float depth0  = inShadowCoord.z - shadowParam.bias.x;
    float depth1  = texture(shadowMap, inShadowCoord.xy).r;
    float shadow  = 1.0;

    if (depth0 >= depth1) {
        shadow = 0.0;
    }

    // Keep the indirect sky term in shadow. Only direct light is occluded.
    float sky = clamp(0.5 + 0.5 * inNormal.y, 0.0, 1.0);
    vec3 ambient = mix(vec3(0.035, 0.068, 0.14), vec3(0.18, 0.34, 0.46), sky);
    diffuse.rgb = ambient + max(diffuse.rgb, vec3(0.0)) * shadow * vec3(0.91, 0.58, 0.27);
    outFragColor = diffuse;
}