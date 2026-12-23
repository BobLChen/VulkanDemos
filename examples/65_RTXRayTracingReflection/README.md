# 65 反射与材质散射

[全部示例](../README.md) · [上一例](../64_RTXRayTracingSimple/README.md) · [下一例](../66_RTXRayTracingHitGroup/README.md)

在多次反弹路径中加入材质相关的反射，观察不同表面的响应。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 65_RTXRayTracingReflection
.\build\examples\Release\65_RTXRayTracingReflection.exe
```

与 64 号保持相同的 Seed、采样数和反弹次数，观察房间内的反射和阴影区域。

## 代码导读

在 [RTXRayTracingReflectionDemo.cpp](RTXRayTracingReflectionDemo.cpp) 中查看 `LoadMaterials` 和 `PrepareRayTracingPipeline`。命中着色器从材质取得参数，根据入射方向和法线生成新的方向。射线生成阶段累乘路径贡献并对像素样本求平均。

材质散射、样本数和路径长度都会影响结果。比较时每次只改变一个量。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 65_RTXRayTracingReflection](../assets/shaders/65_RTXRayTracingReflection/)
- [raygen.rgen](../assets/shaders/65_RTXRayTracingReflection/raygen.rgen)、[result.vert](../assets/shaders/65_RTXRayTracingReflection/result.vert)、[closesthit.rchit](../assets/shaders/65_RTXRayTracingReflection/closesthit.rchit)、[miss.rmiss](../assets/shaders/65_RTXRayTracingReflection/miss.rmiss)、[result.frag](../assets/shaders/65_RTXRayTracingReflection/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 65 --frames 12 --capture
```

检查 `build/validation/65_RTXRayTracingReflection.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `NumberOfSamples`（1、2、3）、`NumberOfBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 65 --exercise --frames 36 --logs build/validation/options
```
