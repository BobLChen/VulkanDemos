# 64 随机采样和多次反弹

[全部示例](../README.md) · [上一例](../63_RTXRayTracingMesh/README.md) · [下一例](../65_RTXRayTracingReflection/README.md)

在室内模型上生成多条随机射线，观察样本数量与噪点的关系。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 64_RTXRayTracingSimple
.\build\examples\Release\64_RTXRayTracingSimple.exe
```

固定 Seed，逐步增大 NumberOfSamples，再改变 NumberOfBounces。比较墙面噪点、反射层次和帧耗时。

## 代码导读

在 [RTXRayTracingSimpleDemo.cpp](RTXRayTracingSimpleDemo.cpp) 中查看 `PrepareRayTracingPipeline` 和 `Draw`。射线生成阶段在像素内部抖动采样。命中阶段更新颜色和散射方向，下一轮从交点继续追踪，直到未命中或达到反弹上限。

主射线使用相机近裁剪距离，二次射线需要较小的起始偏移，以免跳过靠近交点的表面。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 64_RTXRayTracingSimple](../assets/shaders/64_RTXRayTracingSimple/)
- [raygen.rgen](../assets/shaders/64_RTXRayTracingSimple/raygen.rgen)、[result.vert](../assets/shaders/64_RTXRayTracingSimple/result.vert)、[closesthit.rchit](../assets/shaders/64_RTXRayTracingSimple/closesthit.rchit)、[miss.rmiss](../assets/shaders/64_RTXRayTracingSimple/miss.rmiss)、[result.frag](../assets/shaders/64_RTXRayTracingSimple/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 64 --frames 12 --capture
```

检查 `build/validation/64_RTXRayTracingSimple.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `NumberOfSamples`（1、2、3）、`NumberOfBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 64 --exercise --frames 36 --logs build/validation/options
```
