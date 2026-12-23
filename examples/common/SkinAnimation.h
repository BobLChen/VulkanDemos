#pragma once

#include "Demo/DVKCommon.h"
#include "Math/Quat.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace skin_demo
{
    inline vk_demo::DVKTexture* BakeAnimation(
        vk_demo::DVKModel& model, std::vector<float>& keys, bool rotateInstances,
        std::shared_ptr<VulkanDevice> device, vk_demo::DVKCommandBuffer* cmdBuffer)
    {
        keys.assign(1, 0.0f);
        for (const auto& entry : model.GetAnimation().clips)
        {
            const auto& clip = entry.second;
            keys.insert(keys.end(), clip.positions.keys.begin(), clip.positions.keys.end());
            keys.insert(keys.end(), clip.rotations.keys.begin(), clip.rotations.keys.end());
            keys.insert(keys.end(), clip.scales.keys.begin(), clip.scales.keys.end());
        }
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

        // Each bone occupies two texels. The animation offset is stored as an exact float.
        vk_demo::DVKMesh* mesh = model.meshes.at(0);
        const size_t width = 64;
        const size_t bones = mesh->bones.size();
        if (bones == 0 || bones > 256 || keys.size() > (1u << 23) / bones)
        {
            throw std::length_error("Animation exceeds packed bone or texel index range");
        }
        const size_t height = (keys.size() * bones * 2 + width - 1) / width;
        if (height > device->GetDeviceProperties().limits.maxImageDimension2D)
        {
            throw std::length_error("Animation exceeds device texture height");
        }
        std::vector<float> animData(width * height * 4);

        // 存储每一帧所对应的动画数据
        for (size_t i = 0; i < keys.size(); ++i)
        {
            model.GotoAnimation(keys[i]);
            // 数据步长，一个节点的动画数据需要两个Vector存储。
            const size_t step = i * mesh->bones.size() * 8;

            for (size_t j = 0; j < mesh->bones.size(); ++j)
            {
                int32 boneIndex = mesh->bones[j];
                vk_demo::DVKBone* bone = model.bones[boneIndex];
                // 获取骨骼的最终Transform矩阵
                // 也可以使用对偶四元素来替换矩阵的计算
                Matrix4x4 boneTransform = bone->finalTransform;
                boneTransform.Append(mesh->linkNode->GetGlobalMatrix().Inverse());
                if (rotateInstances)
                {
                    boneTransform.AppendRotation(180, Vector3::ForwardVector);
                }
                // 从Transform矩阵中获取四元数以及位移信息
                Quat quat   = boneTransform.ToQuat();
                Vector3 pos = boneTransform.GetOrigin();
                // 转为使用对偶四元数
                float dx = (+0.5f) * ( pos.x * quat.w + pos.y * quat.z - pos.z * quat.y);
                float dy = (+0.5f) * (-pos.x * quat.z + pos.y * quat.w + pos.z * quat.x);
                float dz = (+0.5f) * ( pos.x * quat.y - pos.y * quat.x + pos.z * quat.w);
                float dw = (-0.5f) * ( pos.x * quat.x + pos.y * quat.y + pos.z * quat.z);
                // 计算出当前帧当前骨骼在Texture中的坐标
                const size_t index = step + j * 8;
                animData[index + 0] = quat.x;
                animData[index + 1] = quat.y;
                animData[index + 2] = quat.z;
                animData[index + 3] = quat.w;
                animData[index + 4] = dx;
                animData[index + 5] = dy;
                animData[index + 6] = dz;
                animData[index + 7] = dw;
            }
        }

        return vk_demo::DVKTexture::Create2D(
            reinterpret_cast<const uint8*>(animData.data()),
            static_cast<uint32>(animData.size() * sizeof(float)),
            VK_FORMAT_R32G32B32A32_SFLOAT,
            static_cast<int32>(width),
            static_cast<int32>(height),
            device,
            cmdBuffer
        );
    }
}
