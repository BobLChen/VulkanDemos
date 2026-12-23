#pragma once

#include <algorithm>
#include <array>
#include <limits>
#include <vector>

namespace android_demo
{
    // Preorder BVH for example 44. A missed box skips its entire subtree, so the
    // compute shader needs no per-invocation stack or recursive shader calls.
    class ComputeRayBvh
    {
        using Position = std::array<float, 3>;

        struct Triangle
        {
            Position points[3];
            Position center;
            int mesh;
        };
        std::vector<Triangle> triangles;

        void Emit(std::vector<float>& data, size_t first, size_t last)
        {
            Position low, high;
            low.fill(std::numeric_limits<float>::max());
            high.fill(std::numeric_limits<float>::lowest());
            for (size_t i = first; i < last; ++i) {
                for (const Position& point : triangles[i].points) {
                    for (int k = 0; k < 3; ++k) {
                        low[k] = std::min(low[k], point[k]);
                        high[k] = std::max(high[k], point[k]);
                    }
                }
            }

            const size_t node = data.size();
            const size_t count = last - first;
            // Two vec4s per node: bounds, end offset (in vec4s), and leaf size.
            data.insert(data.end(), {low[0], low[1], low[2], 0, high[0], high[1], high[2], 0});
            if (count <= 4) {
                data[node + 7] = static_cast<float>(count);
                for (size_t i = first; i < last; ++i) {
                    for (const Position& point : triangles[i].points) {
                        data.insert(data.end(), {point[0], point[1], point[2], static_cast<float>(triangles[i].mesh)});
                    }
                }
            } else {
                int axis = 0;
                for (int k = 1; k < 3; ++k) {
                    if (high[k] - low[k] > high[axis] - low[axis]) axis = k;
                }
                const size_t mid = first + count / 2;
                std::nth_element(triangles.begin() + first, triangles.begin() + mid, triangles.begin() + last,
                    [axis](const Triangle& a, const Triangle& b) { return a.center[axis] < b.center[axis]; });
                Emit(data, first, mid);
                Emit(data, mid, last);
            }
            data[node + 3] = static_cast<float>(data.size() / 4);
        }

    public:
        void Add(const vk_demo::DVKPrimitive& primitive, int mesh)
        {
            for (int i = 0; i < primitive.triangleNum; ++i) {
                Triangle t = {};
                t.mesh = mesh;
                for (int j = 0; j < 3; ++j) {
                    const size_t index = primitive.indices[3 * i + j];
                    for (int k = 0; k < 3; ++k) {
                        const float value = primitive.vertices[3 * index + k];
                        t.points[j][k] = value;
                        t.center[k] += value / 3.0f;
                    }
                }
                triangles.push_back(t);
            }
        }

        void Build(std::vector<float>& data)
        {
            Emit(data, 0, triangles.size());
        }
    };
}
