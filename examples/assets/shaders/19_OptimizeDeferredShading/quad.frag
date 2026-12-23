#version 450

layout (input_attachment_index = 0, set = 0, binding = 0) uniform subpassInput inputColor;
layout (input_attachment_index = 1, set = 0, binding = 1) uniform subpassInput inputNormal;
layout (input_attachment_index = 2, set = 0, binding = 2) uniform subpassInput inputDepth;

layout (binding = 3) uniform ParamBlock
{
	vec4 param0;	// (attachmentIndex, zNear, zFar, one)
	vec4 param1;	// (xMaxFar, yMaxFar, padding, padding)
	mat4 invView;
} paramData;

#define NUM_LIGHTS 64
struct PointLight {
	vec4 position;
	vec4 colorAndRadius;
};

layout (binding = 5) uniform LightDataBlock
{
	PointLight lights[NUM_LIGHTS];
} lightDatas;

layout (location = 0) in vec2 inUV0;
layout (location = 1) in vec4 inRay;

layout (location = 0) out vec4 outFragColor;

vec4 zBufferParams;

float Linear01Depth(float z)
{
	return 1.0 / (zBufferParams.x * z + zBufferParams.y);
}

float LinearEyeDepth(float z)
{
	return 1.0 / (zBufferParams.z * z + zBufferParams.w);
}

float DoAttenuation(float range, float d)
{
    return 1.0 - smoothstep(range * 0.75, range, d);
}

void main() 
{
	int attachmentIndex = int(paramData.param0.x);
	float zNear = paramData.param0.y;
	float zFar  = paramData.param0.z;
	float xMaxFar = paramData.param1.x;
	float yMaxFar = paramData.param1.y;

	float zc0 = 1.0 - zFar / zNear;
	float zc1 = zFar / zNear;
	zBufferParams = vec4(zc0, zc1, zc0 / zFar, zc1 / zFar);

	// world position
	float depth   = subpassLoad(inputDepth).r;
	float realZ01 = Linear01Depth(depth);
	vec4 position = vec4(inRay.xyz * realZ01, 1.0);
	position = paramData.invView * position;

	// normal [0, 1] -> [-1, 1]
	vec4 normal  = subpassLoad(inputNormal);
	normal = normal * 2 - 1;

	// albedo color
	vec4 albedo  = subpassLoad(inputColor);

	if (attachmentIndex == 0) {
		if (depth >= 1.0) {
		    vec2 q = inUV0 - 0.5;
		    outFragColor = vec4(vec3(0.01, 0.025, 0.065) + vec3(0.06, 0.16, 0.24) * exp(-6.0 * dot(q, q)), 1);
		    return;
		}
		float sky = 0.5 + 0.5 * normal.y;
		vec3 base = mix(vec3(0.009, 0.014, 0.042), vec3(0.065, 0.124, 0.18), sky);
		outFragColor = vec4(base * (0.54 + 0.46 * albedo.rgb), 1.0);
		for (int i = 0; i < NUM_LIGHTS; ++i)
		{
			vec3 lightDir = lightDatas.lights[i].position.xyz - position.xyz;
			float dist    = length(lightDir);
			float atten   = DoAttenuation(lightDatas.lights[i].colorAndRadius.w, dist);
			float ndotl   = max(0.0, dot(normal.xyz, normalize(lightDir)));
			vec3 diffuse  = lightDatas.lights[i].colorAndRadius.xyz * albedo.xyz * ndotl * atten;

			outFragColor.xyz += diffuse * 1.27;
		}
        outFragColor.rgb = sqrt(outFragColor.rgb / (1.0 + outFragColor.rgb));
	}
	else if (attachmentIndex == 1) {
		outFragColor = albedo;
	} 
	else if (attachmentIndex == 2) {
		outFragColor = position / 1500;
	}
	else if (attachmentIndex == 3) {
		outFragColor = vec4(subpassLoad(inputNormal).rgb, 1.0);
	}
	else {
		// undefined
		outFragColor = vec4(1, 0, 0, 1.0);
	}
}