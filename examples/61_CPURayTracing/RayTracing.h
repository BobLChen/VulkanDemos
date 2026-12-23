#pragma once

#include "Common/Common.h"
#include "Math/Vector3.h"
#include "Demo/DVKCamera.h"
#include "ThreadTask.h"
#include "Material.h"

#define EPSILON 0.0001f

struct HitInfo;
struct Ray;

struct Ray
{
    Vector3     start;
    Vector3     direction;
};

struct HitInfo
{
    bool        hit = false;
    Vector3     pos;
    float       dist = -1;
    Vector3     normal;
    bool        inside = false;
    Material*   material = nullptr;
};

struct Sphere
{
    Vector3     center;
    float       radius;
    Material*   material = nullptr;

    Sphere(const Vector3& inCenter, float inRadius, Material* inMaterial)
        : center(inCenter)
        , radius(inRadius)
        , material(inMaterial)
    {

    }

    HitInfo HitTest(const Ray& ray) const;

};

struct Scene
{
    std::vector<Sphere> spheres;
};

// One task owns a complete scanline. Scene and camera transforms stay immutable while tracing.
class Raytracing : public ThreadTask
{
public:
    Raytracing(const Scene& scene, const Matrix4x4& invProj, const Matrix4x4& invView,
               int32 row, int32 width, int32 height, uint8* pixels)
        : scene(scene), invProj(invProj), invView(invView), row(row), width(width), height(height), pixels(pixels)
    {
    }

    void DoThreadedWork() override;
    void Abandon() override {}

private:
    Vector4 HitScene(int32 column) const;
    HitInfo IntersectScene(const Ray& ray) const;
    Vector4 RayHitScene(const Ray& ray, int32 depth) const;

    const Scene& scene;
    const Matrix4x4& invProj;
    const Matrix4x4& invView;
    int32 row;
    int32 width;
    int32 height;
    uint8* pixels;
};
