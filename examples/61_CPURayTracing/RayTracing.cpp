#include "RayTracing.h"

HitInfo Sphere::HitTest(const Ray& ray) const
{
    Vector3 oc = ray.start - center;
    float b = 2.0f * Vector3::DotProduct(oc, ray.direction);
    float c = Vector3::DotProduct(oc, oc) - radius * radius;
    float h = b * b - 4.0f * c;

    HitInfo hitInfo;
    hitInfo.hit = false;

    if (h < 0.0f)
    {
        return hitInfo;
    }

    const float root = MMath::Sqrt(h);
    float t = (-b - root) * 0.5f;
    if (t <= EPSILON) {
        t = (-b + root) * 0.5f;
        if (t <= EPSILON) {
            return hitInfo;
        }
        hitInfo.inside = true;
    }

    hitInfo.hit      = t > EPSILON;
    hitInfo.dist     = t;
    hitInfo.pos      = ray.start + ray.direction * t;
    hitInfo.normal   = (hitInfo.pos - center) / (hitInfo.inside ? -radius : radius);
    hitInfo.material = material;

    return hitInfo;
}

static uint8 DisplayByte(float value)
{
    const float gamma = MMath::Pow(MMath::Clamp(value, 0.0f, 1.0f), 1.0f / 2.2f);
    return static_cast<uint8>(255.0f * gamma + 0.5f);
}

void Raytracing::DoThreadedWork()
{
    SeedSamples(static_cast<uint32>(row));
    for (int32 x = 0; x < width; ++x)
    {
        const Vector4 color = HitScene(x);
        uint8* rgb = pixels + x * 4;
        rgb[0] = DisplayByte(color.x);
        rgb[1] = DisplayByte(color.y);
        rgb[2] = DisplayByte(color.z);
        rgb[3] = 255;
    }
}

Vector4 Raytracing::HitScene(int32 column) const
{
    Vector4 color(0, 0, 0, 0);
    const int32 sampleCount = 10;
    const Vector3 pos = invView.GetOrigin();
    for (int32 i = 0; i < sampleCount; ++i)
    {
        const float u = (static_cast<float>(column) + NextSample()) / static_cast<float>(width);
        const float v = (static_cast<float>(row) + NextSample()) / static_cast<float>(height);
        const Vector3 clip(2.0f * u - 1.0f, 1.0f - 2.0f * v, 1.0f);
        const Vector3 viewDir = invProj.TransformPosition(clip);
        Ray ray;
        ray.start = pos;
        ray.direction = invView.TransformVector(viewDir).GetSafeNormal();
        color += RayHitScene(ray, 25);
    }
    return color / static_cast<float>(sampleCount);
}

HitInfo Raytracing::IntersectScene(const Ray& ray) const
{
    HitInfo info;
    info.dist = MAX_flt;
    for (const Sphere& sphere : scene.spheres)
    {
        const HitInfo hit = sphere.HitTest(ray);
        if (hit.hit && hit.dist < info.dist) {
            info = hit;
        }
    }
    return info;
}

Vector4 Raytracing::RayHitScene(const Ray& ray, int32 depth) const
{
    HitInfo hitInfo = IntersectScene(ray);

    if (hitInfo.hit)
    {
        if (depth <= 0)
        {
            return Vector4(0, 0, 0, 1.0);
        }

        Vector4 attenuation;
        Ray reflect;

        if (hitInfo.material->Scatter(ray, hitInfo, attenuation, reflect))
        {
            return attenuation * RayHitScene(reflect, depth - 1);
        }
        else
        {
            return Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
    else
    {
        float t = (ray.direction.y + 1.0f) * 0.5f;
        return (1.0f - t) * Vector4(1.0f, 0.80f, 0.65f, 1.0f) + t * Vector4(0.10f, 0.30f, 0.70f, 1.0f);
    }
}