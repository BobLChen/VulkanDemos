# 44 计算着色器光线追踪

[全部示例](../README.md) · [上一例](../43_ComputeParticles/README.md) · [下一例](../45_ComputeFrustum/README.md)

使用普通计算管线从每个像素发射视线并写入结果图像。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 44_ComputeRaytracing
.\build\examples\Release\44_ComputeRaytracing.exe
```

观察房间内物体、镜面和光源的关系。改变相机方向，检查画面边缘是否仍有连续像素。

## 代码导读

在 [ComputeRaytracingDemo.cpp](ComputeRaytracingDemo.cpp) 中查看 `SetupComputeCommand` 和 `SetupGfxCommand`。将场景几何与材质组织到 GPU 缓冲中。计算着色器在像素中心生成射线，求交并计算照明，随后用全屏绘制显示存储图像。

本例用计算着色器实现求交，可以和 61 号的 CPU 实现、62 号的硬件光追入口对照。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 44_ComputeRaytracing](../assets/shaders/44_ComputeRaytracing/)
- [Raytracing.comp](../assets/shaders/44_ComputeRaytracing/Raytracing.comp)、[Texture.vert](../assets/shaders/44_ComputeRaytracing/Texture.vert)、[Texture.frag](../assets/shaders/44_ComputeRaytracing/Texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 44 --frames 12 --capture
```

检查 `build/validation/44_ComputeRaytracing.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
