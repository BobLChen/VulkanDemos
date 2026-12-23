#version 450

layout (set = 0, binding = 1) uniform UBOParam 
{
	float omega;
	float k;
	float cutoff;
	float padding;
} params;

layout (location = 0) in vec2 inUV0;

layout (location = 0) out vec4 outFragColor;

float PreCompute(float omega, float k, float CutOff, float u, float v)
{
	float left = 0.36 * cos(omega * v) + 0.1;
	float right = v / max(k, 1e-5) + CutOff;
	if (right <= left) {
		return step(right, u);
	}
	float t = clamp((u - left) / (right - left), 0.0, 1.0);
	return 0.5 - 0.5 * cos(3.14159265 * t);
}

void main() 
{
	float bias = PreCompute(params.omega, params.k, params.cutoff, inUV0.x, inUV0.y);
	vec3 ink = mix(vec3(0.03, 0.08, 0.22), vec3(0.04, 0.79, 0.82), smoothstep(0.0, 0.62, bias));
    ink = mix(ink, vec3(1.0, 0.72, 0.26), smoothstep(0.55, 1.0, bias));
    float band = abs(fract(bias * 10.0) - 0.5);
    float line = 1.0 - smoothstep(0.0, max(0.0001, fwidth(bias) * 12.0), band);
    outFragColor = vec4(mix(ink, vec3(1.0), 0.55 * line), 1.0);
}