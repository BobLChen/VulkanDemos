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
	outFragColor.rgba = vec4(bias, bias, bias, 1.0);
}