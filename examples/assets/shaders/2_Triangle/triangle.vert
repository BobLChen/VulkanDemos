#version 450

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec3 inColor;

layout (binding = 0) uniform UBO 
{
	mat4 modelMatrix;
	mat4 viewMatrix;
	mat4 projectionMatrix;
} ubo;

layout (location = 0) out vec3 outColor;
layout (location = 1) flat out int grid;

out gl_PerVertex 
{
    vec4 gl_Position;   
};

void main() 
{
    grid = gl_InstanceIndex;
    if (grid != 0) {
        vec2 corner = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
        outColor = vec3(corner, 0.0);
        gl_Position = vec4(corner * 2.0 - 1.0, 0.99999, 1.0);
        return;
    }
    outColor = inColor;
	gl_Position = ubo.projectionMatrix * ubo.viewMatrix * ubo.modelMatrix * vec4(inPos.xyz, 1.0);
    gl_Position.xy *= 1.21;
}
