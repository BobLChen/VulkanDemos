#version 460
#extension GL_EXT_ray_tracing : require

layout (location = 0) rayPayloadInEXT vec4 payload;

void main()
{
    vec3 d = gl_WorldRayDirectionEXT;
    vec3 sky = mix(vec3(.018, .034, .1), vec3(.45, .72, .91), exp(-abs(d.y) * 4.));
    if (d.y < -.001)
    {
        vec3 at = gl_WorldRayOriginEXT - d * gl_WorldRayOriginEXT.y / d.y;
        float fade = exp(-dot(at, at) * .035);
        float grid = step(.965, max(fract(at.x), fract(at.z)));
        sky = mix(sky, vec3(.045, .105, .151) + grid * .1, fade);
    }
    payload = vec4(sky, 0.);
}
