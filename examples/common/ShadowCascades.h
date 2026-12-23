#pragma once

#include "Demo/DVKCommon.h"
#include <cfloat>

// Four nested camera frusta share a 2 x 2 shadow atlas.
class ShadowCascades
{
    struct Triangle
    {
        Vector4 v[3];
        bool    culled = false;
    };

    struct Frustum
    {
        Vector3 origin;               // origin of the frustum (and projection).
        Vector4 orientation;          // Unit quaternion representing rotation.

        float   rightSlope;           // Positive X slope (X/Z).
        float   leftSlope;            // Negative X slope.
        float   topSlope;             // Positive Y slope (Y/Z).
        float   bottomSlope;          // Negative Y slope.
        float   zNear;                // Z of the near plane and far plane.
        float   zFar;                 // Z of the near plane and far plane.
    };

    static void ExtentAABBPoints(Vector4* aabbPoints, const Vector4& center, const Vector4& extent)
    {
        static const Vector4 extents[] =
        {
            Vector4( 1.0f,  1.0f, -1.0f,  1.0f),
            Vector4(-1.0f,  1.0f, -1.0f,  1.0f),
            Vector4( 1.0f, -1.0f, -1.0f,  1.0f),
            Vector4(-1.0f, -1.0f, -1.0f,  1.0f),
            Vector4( 1.0f,  1.0f,  1.0f,  1.0f),
            Vector4(-1.0f,  1.0f,  1.0f,  1.0f),
            Vector4( 1.0f, -1.0f,  1.0f,  1.0f),
            Vector4(-1.0f, -1.0f,  1.0f,  1.0f)
        };

        for (int32 index = 0; index < 8; ++index)
        {
            aabbPoints[index] = extents[index] * extent + center;
        }
    }

    static void ComputeFrustumFromProjection(Frustum& out, const Matrix4x4& projection)
    {
        static Vector4 homogenousPoints[6] =
        {
            Vector4( 1.0f,  0.0f, 1.0f, 1.0f),   // right (at far plane)
            Vector4(-1.0f,  0.0f, 1.0f, 1.0f),   // left
            Vector4( 0.0f,  1.0f, 1.0f, 1.0f),   // top
            Vector4( 0.0f, -1.0f, 1.0f, 1.0f),   // bottom
            Vector4( 0.0f,  0.0f, 0.0f, 1.0f),   // near
            Vector4( 0.0f,  0.0f, 1.0f, 1.0f)    // far
        };

        Matrix4x4 matInverse = projection.Inverse();

        // Compute the frustum corners in world space.
        Vector4 points[6];
        for (int32 i = 0; i < 6; ++i)
        {
            points[i] = matInverse.TransformVector4(homogenousPoints[i]);
            points[i] = points[i] / points[i].z;
        }

        out.origin      = Vector3(0.0f, 0.0f, 0.0f);
        out.orientation = Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        out.rightSlope  = points[0].x;
        out.leftSlope   = points[1].x;
        out.topSlope    = points[2].y;
        out.bottomSlope = points[3].y;
        out.zNear       = points[4].z;
        out.zFar        = points[5].z;

        return;
    }

    static Vector4 VectorSelect(const Vector4& v1, const Vector4& v2, const Vector4& control)
    {
        Vector4 result;
        result.x = MMath::Lerp(v1.x, v2.x, control.x);
        result.y = MMath::Lerp(v1.y, v2.y, control.y);
        result.z = MMath::Lerp(v1.z, v2.z, control.z);
        result.w = MMath::Lerp(v1.w, v2.w, control.w);
        return result;
    }

    static void CreateFrustumPointsFromCascadeInterval(float cascadeIntervalBegin, float cascadeIntervalEnd, const Matrix4x4& projection, Vector4* cornerPointsWorld)
    {
        static const Vector4 grabY = Vector4(0, 1, 0, 0);
        static const Vector4 grabX = Vector4(1, 0, 0, 0);

        Frustum viewFrust;
        ComputeFrustumFromProjection(viewFrust, projection);
        viewFrust.zNear = cascadeIntervalBegin;
        viewFrust.zFar  = cascadeIntervalEnd;

        Vector4 rightTop       = Vector4(viewFrust.rightSlope, viewFrust.topSlope,    1.0f,            1.0f);
        Vector4 leftBottom     = Vector4(viewFrust.leftSlope,  viewFrust.bottomSlope, 1.0f,            1.0f);
        Vector4 vecNear        = Vector4(viewFrust.zNear,      viewFrust.zNear,       viewFrust.zNear, 1.0f);
        Vector4 vecFar         = Vector4(viewFrust.zFar,       viewFrust.zFar,        viewFrust.zFar,  1.0f);
        Vector4 rightTopNear   = rightTop * vecNear;
        Vector4 rightTopFar    = rightTop * vecFar;
        Vector4 leftBottomNear = leftBottom * vecNear;
        Vector4 leftBottomFar  = leftBottom * vecFar;

        cornerPointsWorld[0] = rightTopNear;
        cornerPointsWorld[1] = VectorSelect(rightTopNear, leftBottomNear, grabX);
        cornerPointsWorld[2] = leftBottomNear;
        cornerPointsWorld[3] = VectorSelect(rightTopNear, leftBottomNear, grabY);

        cornerPointsWorld[4] = rightTopFar;
        cornerPointsWorld[5] = VectorSelect(rightTopFar, leftBottomFar, grabX);
        cornerPointsWorld[6] = leftBottomFar;
        cornerPointsWorld[7] = VectorSelect(rightTopFar, leftBottomFar, grabY);
    }

    static Vector4 VectorMin(const Vector4& a, const Vector4& b)
    {
        Vector4 result;
        result.x = MMath::Min(a.x, b.x);
        result.y = MMath::Min(a.y, b.y);
        result.z = MMath::Min(a.z, b.z);
        result.w = MMath::Min(a.w, b.w);
        return result;
    }

    static Vector4 VectorMax(const Vector4& a, const Vector4& b)
    {
        Vector4 result;
        result.x = MMath::Max(a.x, b.x);
        result.y = MMath::Max(a.y, b.y);
        result.z = MMath::Max(a.z, b.z);
        result.w = MMath::Max(a.w, b.w);
        return result;
    }

    static void ComputeNearAndFar(float& nearPlane, float& farPlane, const Vector4& lightCameraOrthographicMin, const Vector4& lightCameraOrthographicMax, Vector4* pointsInCameraView)
    {
        static const int32 aabbTriIndexes[] =
        {
            0, 1, 2,  1, 2, 3,
            4, 5, 6,  5, 6, 7,
            0, 2, 4,  2, 4, 6,
            1, 3, 5,  3, 5, 7,
            0, 1, 4,  1, 4, 5,
            2, 3, 6,  3, 6, 7
        };

        nearPlane = FLT_MAX;
        farPlane  = -FLT_MAX;

        Triangle triangleList[16];
        triangleList[0].v[0] = pointsInCameraView[0];
        triangleList[0].v[1] = pointsInCameraView[1];
        triangleList[0].v[2] = pointsInCameraView[2];

        int32 pointPassesCollision[3];

        float lightCameraOrthographicMinX = lightCameraOrthographicMin.x;
        float lightCameraOrthographicMaxX = lightCameraOrthographicMax.x;
        float lightCameraOrthographicMinY = lightCameraOrthographicMin.y;
        float lightCameraOrthographicMaxY = lightCameraOrthographicMax.y;

        for (int32 aabbTriIndex = 0; aabbTriIndex < 12; ++aabbTriIndex)
        {
            triangleList[0].v[0] = pointsInCameraView[aabbTriIndexes[aabbTriIndex * 3 + 0]];
            triangleList[0].v[1] = pointsInCameraView[aabbTriIndexes[aabbTriIndex * 3 + 1]];
            triangleList[0].v[2] = pointsInCameraView[aabbTriIndexes[aabbTriIndex * 3 + 2]];
            triangleList[0].culled = false;

            int32 triangleCnt = 1;

            for (int32 frustumPlaneIndex = 0; frustumPlaneIndex < 4; ++frustumPlaneIndex)
            {
                float edge = 0.0f;
                int32 component = 0;

                if (frustumPlaneIndex == 0)
                {
                    edge = lightCameraOrthographicMinX;
                    component = 0;
                }
                else if (frustumPlaneIndex == 1)
                {
                    edge = lightCameraOrthographicMaxX;
                    component = 0;
                }
                else if (frustumPlaneIndex == 2)
                {
                    edge = lightCameraOrthographicMinY;
                    component = 1;
                }
                else
                {
                    edge = lightCameraOrthographicMaxY;
                    component = 1;
                }

                for (int32 triIdx = 0; triIdx < triangleCnt; ++triIdx)
                {
                    if (!triangleList[triIdx].culled)
                    {
                        int32 insideVertCount = 0;

                        if (frustumPlaneIndex == 0 )
                        {
                            for (int32 triPtIdx = 0; triPtIdx < 3; ++triPtIdx)
                            {
                                if (triangleList[triIdx].v[triPtIdx].x > lightCameraOrthographicMin.x)
                                {
                                    pointPassesCollision[triPtIdx] = 1;
                                }
                                else
                                {
                                    pointPassesCollision[triPtIdx] = 0;
                                }
                                insideVertCount += pointPassesCollision[triPtIdx];
                            }
                        }
                        else if (frustumPlaneIndex == 1)
                        {
                            for (int32 triPtIdx = 0; triPtIdx < 3; ++triPtIdx)
                            {
                                if (triangleList[triIdx].v[triPtIdx].x < lightCameraOrthographicMax.x)
                                {
                                    pointPassesCollision[triPtIdx] = 1;
                                }
                                else
                                {
                                    pointPassesCollision[triPtIdx] = 0;
                                }
                                insideVertCount += pointPassesCollision[triPtIdx];
                            }
                        }
                        else if (frustumPlaneIndex == 2)
                        {
                            for (int32 triPtIdx = 0; triPtIdx < 3; ++triPtIdx)
                            {
                                if (triangleList[triIdx].v[triPtIdx].y > lightCameraOrthographicMin.y)
                                {
                                    pointPassesCollision[triPtIdx] = 1;
                                }
                                else
                                {
                                    pointPassesCollision[triPtIdx] = 0;
                                }
                                insideVertCount += pointPassesCollision[triPtIdx];
                            }
                        }
                        else
                        {
                            for (int32 triPtIdx = 0; triPtIdx < 3; ++triPtIdx)
                            {
                                if (triangleList[triIdx].v[triPtIdx].y < lightCameraOrthographicMax.y)
                                {
                                    pointPassesCollision[triPtIdx] = 1;
                                }
                                else
                                {
                                    pointPassesCollision[triPtIdx] = 0;
                                }
                                insideVertCount += pointPassesCollision[triPtIdx];
                            }
                        }

                        if (pointPassesCollision[1] && !pointPassesCollision[0])
                        {
                            Vector4 tempOrder = triangleList[triIdx].v[0];
                            triangleList[triIdx].v[0] = triangleList[triIdx].v[1];
                            triangleList[triIdx].v[1] = tempOrder;
                            pointPassesCollision[0]   = true;
                            pointPassesCollision[1]   = false;
                        }

                        if (pointPassesCollision[2] && !pointPassesCollision[1])
                        {
                            Vector4 tempOrder = triangleList[triIdx].v[1];
                            triangleList[triIdx].v[1] = triangleList[triIdx].v[2];
                            triangleList[triIdx].v[2] = tempOrder;
                            pointPassesCollision[1]   = true;
                            pointPassesCollision[2]   = false;
                        }

                        if (pointPassesCollision[1] && !pointPassesCollision[0])
                        {
                            Vector4 tempOrder = triangleList[triIdx].v[0];
                            triangleList[triIdx].v[0] = triangleList[triIdx].v[1];
                            triangleList[triIdx].v[1] = tempOrder;
                            pointPassesCollision[0]   = true;
                            pointPassesCollision[1]   = false;
                        }

                        if (insideVertCount == 0)
                        {
                            triangleList[triIdx].culled = true;
                        }
                        else if (insideVertCount == 1)
                        {
                            triangleList[triIdx].culled = false;

                            Vector4 vVert0ToVert1 = triangleList[triIdx].v[1] - triangleList[triIdx].v[0];
                            Vector4 vVert0ToVert2 = triangleList[triIdx].v[2] - triangleList[triIdx].v[0];

                            float hitPointTimeRatio     = edge - triangleList[triIdx].v[0][component];
                            float distanceAlongVector01 = hitPointTimeRatio / vVert0ToVert1[component];
                            float distanceAlongVector02 = hitPointTimeRatio / vVert0ToVert2[component];

                            vVert0ToVert1 *= distanceAlongVector01;
                            vVert0ToVert1 += triangleList[triIdx].v[0];
                            vVert0ToVert2 *= distanceAlongVector02;
                            vVert0ToVert2 += triangleList[triIdx].v[0];

                            triangleList[triIdx].v[1] = vVert0ToVert2;
                            triangleList[triIdx].v[2] = vVert0ToVert1;
                        }
                        else if (insideVertCount == 2)
                        {
                            triangleList[triangleCnt]       = triangleList[triIdx + 1];
                            triangleList[triIdx].culled     = false;
                            triangleList[triIdx + 1].culled = false;

                            Vector4 vert2ToVert0 = triangleList[triIdx].v[0] - triangleList[triIdx].v[2];
                            Vector4 vert2ToVert1 = triangleList[triIdx].v[1] - triangleList[triIdx].v[2];

                            float hitPointTime20        =  edge - triangleList[triIdx].v[2][component];
                            float distanceAlongVector20 = hitPointTime20 / vert2ToVert0[component];

                            vert2ToVert0 *= distanceAlongVector20;
                            vert2ToVert0 += triangleList[triIdx].v[2];

                            triangleList[triIdx + 1].v[0] = triangleList[triIdx].v[0];
                            triangleList[triIdx + 1].v[1] = triangleList[triIdx].v[1];
                            triangleList[triIdx + 1].v[2] = vert2ToVert0;

                            float hitPointTime21        = edge - triangleList[triIdx].v[2][component];
                            float distanceAlongVector21 = hitPointTime21 / vert2ToVert1[component];
                            vert2ToVert1 *= distanceAlongVector21;
                            vert2ToVert1 += triangleList[triIdx].v[2];
                            triangleList[triIdx].v[0] = triangleList[triIdx + 1].v[1];
                            triangleList[triIdx].v[1] = triangleList[triIdx + 1].v[2];
                            triangleList[triIdx].v[2] = vert2ToVert1;

                            triIdx       += 1;
                            triangleCnt += 1;
                        }
                        else
                        {
                            triangleList[triIdx].culled = false;
                        }
                    }
                }
            }

            for (int32 index = 0; index < triangleCnt; ++index)
            {
                if (!triangleList[index].culled)
                {
                    for (int32 vertind = 0; vertind < 3; ++vertind)
                    {
                        float triangleCoordZ = triangleList[index].v[vertind].z;
                        if (nearPlane > triangleCoordZ)
                        {
                            nearPlane = triangleCoordZ;
                        }

                        if (farPlane < triangleCoordZ)
                        {
                            farPlane = triangleCoordZ;
                        }
                    }
                }
            }
        }
    }

    //--------------------------------------------------------------------------------------
    // File: CascadedShadowsManger.cpp
    //
    // This is where the shadows are calculated and rendered.
    //
    // Copyright (c) Microsoft Corporation. All rights reserved.
    //--------------------------------------------------------------------------------------
public:
    static void Update(vk_demo::DVKCamera& view, vk_demo::DVKCamera& light, float atlasWidth,
                       const float (&partitions)[4], vk_demo::DVKCamera (&cameras)[4],
                       float (&distances)[4], const Vector4& center, const Vector4& extent)
    {
        static const Vector4 vector1100(1.0f, 1.0f, 0.0f, 0.0f);
        static const Vector4 vectorHalf(0.5f, 0.5f, 0.5f, 0.5f);

        Matrix4x4 viewCameraView    = view.GetView();
        Matrix4x4 inverseViewCamera = viewCameraView.Inverse();
        Matrix4x4 lightView         = light.GetView();

        // Light space scene aabb
        Vector4 sceneAABBPointsLightSpace[8];
        ExtentAABBPoints(sceneAABBPointsLightSpace, center, extent);
        for (int32 index = 0; index < 8; ++index)
        {
            sceneAABBPointsLightSpace[index] = lightView.TransformVector4(sceneAABBPointsLightSpace[index]);
        }

        // cascade infos
        float cameraNearFarRange   = view.GetFar() - view.GetNear();
        float cascadePartitionsMax = 100;

        // calc cascade projection
        for (int32 cascadeIndex = 0; cascadeIndex < 4; ++cascadeIndex)
        {
            const float frustumIntervalBegin = view.GetNear();
            const float frustumIntervalEnd = frustumIntervalBegin + partitions[cascadeIndex] / cascadePartitionsMax * cameraNearFarRange;

            Vector4 frustumPoints[8];
            CreateFrustumPointsFromCascadeInterval(frustumIntervalBegin, frustumIntervalEnd, view.GetProjection(), frustumPoints);

            static Vector4 lightCameraOrthographicMin(MAX_flt, MAX_flt, MAX_flt, MAX_flt);
            static Vector4 lightCameraOrthographicMax(-MAX_flt, -MAX_flt, -MAX_flt, -MAX_flt);
            static Vector4 tempTranslatedCornerPoint(0, 0, 0, 0);

            for (int32 icpIndex = 0; icpIndex < 8; ++icpIndex)
            {
                frustumPoints[icpIndex]    = inverseViewCamera.TransformVector4(frustumPoints[icpIndex]);
                tempTranslatedCornerPoint  = lightView.TransformVector4(frustumPoints[icpIndex]);
                lightCameraOrthographicMin = VectorMin(tempTranslatedCornerPoint, lightCameraOrthographicMin);
                lightCameraOrthographicMax = VectorMax(tempTranslatedCornerPoint, lightCameraOrthographicMax);
            }

            // Each cascade occupies one quadrant. Snap only the projected axes.
            const float diagonal = MMath::Max((frustumPoints[0] - frustumPoints[6]).Size3(), KINDA_SMALL_NUMBER);
            const Vector4 padding = (Vector4(diagonal, diagonal, diagonal, diagonal) -
                (lightCameraOrthographicMax - lightCameraOrthographicMin)) * vectorHalf * vector1100;
            lightCameraOrthographicMax += padding;
            lightCameraOrthographicMin -= padding;

            const float texel = diagonal / (0.5f * atlasWidth);
            lightCameraOrthographicMin.x = MMath::FloorToFloat(lightCameraOrthographicMin.x / texel) * texel;
            lightCameraOrthographicMin.y = MMath::FloorToFloat(lightCameraOrthographicMin.y / texel) * texel;
            lightCameraOrthographicMax.x = lightCameraOrthographicMin.x + diagonal;
            lightCameraOrthographicMax.y = lightCameraOrthographicMin.y + diagonal;

            float nearPlane = 0.0f;
            float farPlane  = 10000.0f;
            ComputeNearAndFar(nearPlane, farPlane, lightCameraOrthographicMin, lightCameraOrthographicMax, sceneAABBPointsLightSpace );

            if (!(farPlane > nearPlane)) {
                // An empty slice can miss the scene bounds entirely.
                nearPlane = light.GetNear();
                farPlane = light.GetFar();
            }

            cameras[cascadeIndex].SetTransform(light.GetTransform());
            cameras[cascadeIndex].Orthographic(lightCameraOrthographicMin.x, lightCameraOrthographicMax.x, lightCameraOrthographicMin.y, lightCameraOrthographicMax.y, nearPlane, farPlane);
            distances[cascadeIndex] = frustumIntervalEnd;
        }
    }
};
