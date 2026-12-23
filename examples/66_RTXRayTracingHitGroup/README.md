# 66 多个命中组与材质分派

[全部示例](../README.md) · [上一例](../65_RTXRayTracingReflection/README.md) · [下一例](../67_RTXRayTracingMonteCarlo/README.md)

用多组最近命中着色器处理不同类型的表面。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 66_RTXRayTracingHitGroup
.\build\examples\Release\66_RTXRayTracingHitGroup.exe
```

观察同一场景中的不透明、反射和透射表面。改变反弹次数，比较隔着透明表面能看见的细节。

## 代码导读

在 [RTXRayTracingHitGroupDemo.cpp](RTXRayTracingHitGroupDemo.cpp) 中查看 `PrepareRayTracingPipeline` 和 `PrepareShaderBindingTab`。为漫反射、朗伯、金属和介质等路径各自建立命中组。顶层实例指定记录偏移，追踪时通过绑定表选择对应逻辑。

实例记录偏移必须与着色器组排列一致。调整组顺序时应检查构建实例和填充绑定表的两处代码。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 66_RTXRayTracingHitGroup](../assets/shaders/66_RTXRayTracingHitGroup/)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 66 --frames 12 --capture
```

检查 `build/validation/66_RTXRayTracingHitGroup.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `NumberOfSamples`（1、2、3）、`NumberOfBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 66 --exercise --frames 36 --logs build/validation/options
```
