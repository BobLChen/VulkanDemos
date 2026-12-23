# 67 蒙特卡洛逐帧累积

[全部示例](../README.md) · [上一例](../66_RTXRayTracingHitGroup/README.md) · [下一例](../68_RTXPathTracing/README.md)

对四个角色所在场景持续采样，让静止画面逐渐收敛。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 67_RTXRayTracingMonteCarlo
.\build\examples\Release\67_RTXRayTracingMonteCarlo.exe
```

静置数秒观察噪点减少。移动相机或修改 NumberOfSamples 与 NumberOfBounces，检查旧轮廓是否消失。空格可重置历史。

## 代码导读

在 [RTXRayTracingMonteCarloDemo.cpp](RTXRayTracingMonteCarloDemo.cpp) 中查看 `UpdateUniformBuffer` 和 `Draw`。读取 boy.glb，按粗糙度与金属度采样材质。在浮点存储图像中累加线性颜色，显示阶段除以有效帧数再执行伽马转换。

首帧不能读取未初始化的历史图像。触发重置的条件是实际相机变换或采样设置发生变化。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 67_RTXRayTracingMonteCarlo](../assets/shaders/67_RTXRayTracingMonteCarlo/)
- [raygen.rgen](../assets/shaders/67_RTXRayTracingMonteCarlo/raygen.rgen)、[result.vert](../assets/shaders/67_RTXRayTracingMonteCarlo/result.vert)、[closesthit.rchit](../assets/shaders/67_RTXRayTracingMonteCarlo/closesthit.rchit)、[miss.rmiss](../assets/shaders/67_RTXRayTracingMonteCarlo/miss.rmiss)、[result.frag](../assets/shaders/67_RTXRayTracingMonteCarlo/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 67 --frames 12 --capture
```

检查 `build/validation/67_RTXRayTracingMonteCarlo.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `NumberOfSamples`（1、2、3）、`NumberOfBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 67 --exercise --frames 36 --logs build/validation/options
```
