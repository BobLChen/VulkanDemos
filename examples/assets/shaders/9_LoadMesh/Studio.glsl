// Signed world normal. The cool sky and warm edge keep dark surfaces readable.
vec3 studioLight(vec3 normal, vec3 albedo, float gloss)
{
    vec3 n = normalize(normal);
    vec3 key = normalize(vec3(-0.53, 0.84, -0.72));
    float facing = clamp(-n.z, 0.0, 1.0);
    float diffuse = max(0.0, dot(key, n));
    float sheen = pow(max(0.0, dot(n, normalize(key + vec3(0, 0, -1)))), 36.0);
    float rim = pow(1.0 - facing, 3.0) * smoothstep(-0.6, 1.0, n.x);
    vec3 fill = mix(vec3(0.13, 0.11, 0.18), vec3(0.32, 0.46, 0.58), 0.5 + 0.5 * n.y);
    return albedo * (fill + diffuse * vec3(0.92, 0.85, 0.75))
         + gloss * sheen * vec3(0.88, 0.99, 1.0) + rim * vec3(0.88, 0.58, 0.28);
}
