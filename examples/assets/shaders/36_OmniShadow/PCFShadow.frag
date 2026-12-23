#version 450

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec3 inLightDir;

layout (binding = 1) uniform LightMVPBlock 
{
	vec4 position;
    vec4 bias;
} lightParam;

layout (binding  = 2) uniform samplerCube shadowMap;

layout (location = 0) out vec4 outFragColor;

float CalcAttenuation(float range, float d)
{
    return 1.0 - smoothstep(range * 0.75, range, d);
}

vec3 sampleOffsetDirections[20] = vec3[]
(
   vec3(1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1), 
   vec3(1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
   vec3(1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
   vec3(1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
   vec3(0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1)
);

void main() 
{
    vec4 diffuse  = vec4(1.0, 1.0, 1.0, 1.0);

    float dist    = length(inLightDir);
    vec3 lightDir = inLightDir / dist;
    float atten   = CalcAttenuation(lightParam.position.w, dist);
    
    diffuse.xyz  = dot(-lightDir, inNormal) * diffuse.xyz * atten; 
    outFragColor = diffuse;

    float shadow = 0.0;
    for (int i = 0; i < 20; ++i)
    {
        float depth  = texture(shadowMap, lightDir + sampleOffsetDirections[i] * lightParam.bias.y).r;
        shadow += (dist <= depth + lightParam.bias.x) ? 1.0 : 0.0;
    }
    shadow /= 20.0;
    
    // Keep the indirect sky term in shadow. Only direct light is occluded.
    float sky = clamp(0.5 + 0.5 * inNormal.y, 0.0, 1.0);
    vec3 ambient = mix(vec3(0.035, 0.068, 0.14), vec3(0.18, 0.34, 0.46), sky);
    diffuse.rgb = ambient + max(diffuse.rgb, vec3(0.0)) * shadow * vec3(0.91, 0.58, 0.27);

    // diffuse.xyz  = vec3(dist / 25.0f);
    outFragColor = diffuse;
}