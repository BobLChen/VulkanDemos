layout (push_constant) uniform Settings
{
    float time;
    float aspect;
    int mode;
    float value;
    vec4 data;
} pc;

vec2 positionOf(uint i)
{
    float f = (float(i) + .5) / 4096.;
    float a = float(i) * 2.3999632 + pc.time * (.25 + .7 * f);
    float r = .035 + .59 * sqrt(f);
    return vec2(1.32 * cos(a), .73 * sin(a)) * r;
}
