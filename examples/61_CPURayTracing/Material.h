#pragma once

#include "Common/Common.h"
#include "Math/Vector3.h"
#include "Math/Vector4.h"

// Re-seed the sampling sequence per scanline, independent of worker scheduling.
void SeedSamples(uint32 row);
float NextSample();

struct Ray;
struct HitInfo;

class Material
{
public:

    virtual bool Scatter(const Ray& ray, const HitInfo& hitInfo, Vector4& attenuation, Ray& reflect) const = 0;

protected:

    const Vector3 RandomUnit() const
    {
        const float z = 2.0f * NextSample() - 1.0f;
        const float angle = 2.0f * PI * NextSample();
        const float radius = MMath::Sqrt(MMath::Max(0.0f, 1.0f - z * z));
        return Vector3(radius * MMath::Cos(angle), radius * MMath::Sin(angle), z);
    }

};

class DiffuseMaterial : public Material
{
public:

    DiffuseMaterial(const Vector4& inAlbedo)
        : albedo(inAlbedo)
    {

    }

    bool Scatter(const Ray& ray, const HitInfo& hitInfo, Vector4& attenuation, Ray& reflect) const override;

    Vector4 albedo;

protected:

};

class MetalMaterial : public Material
{
public:

    MetalMaterial(const Vector4& inAlbedo, float inRoughness)
        : albedo(inAlbedo)
        , roughness(inRoughness)
    {

    }

    bool Scatter(const Ray& ray, const HitInfo& hitInfo, Vector4& attenuation, Ray& reflect) const override;

    Vector4 albedo;

    float roughness = 0.0f;

protected:

};