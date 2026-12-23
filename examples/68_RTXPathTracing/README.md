# 68 路径追踪与多重重要性采样

[全部示例](../README.md) · [上一例](../67_RTXRayTracingMonteCarlo/README.md) · [下一例](../69_TileBasedForwardRendering/README.md)

在室内场景中结合直接光源采样和材质采样估计路径能量。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 68_RTXPathTracing
.\build\examples\Release\68_RTXPathTracing.exe
```

先静置观察收敛，再改变 MaxBounces。比较墙角间接光和噪点变化，按空格检查历史是否重置。

## 代码导读

在 [RTXPathTracingDemo.cpp](RTXPathTracingDemo.cpp) 中查看 `LoadLights` 和 `PrepareRayTracingPipeline`。射线生成阶段处理路径反弹和阴影射线。光源与材质的概率密度参与多重重要性采样，较长路径用俄罗斯轮盘法终止，结果在线性空间累积。

最近命中和未命中使用传入载荷，射线生成使用传出载荷。发射阴影射线之前要保存原始命中数据。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 68_RTXPathTracing](../assets/shaders/68_RTXPathTracing/)
- [raygen.rgen](../assets/shaders/68_RTXPathTracing/raygen.rgen)、[result.vert](../assets/shaders/68_RTXPathTracing/result.vert)、[closesthit.rchit](../assets/shaders/68_RTXPathTracing/closesthit.rchit)、[miss.rmiss](../assets/shaders/68_RTXPathTracing/miss.rmiss)、[result.frag](../assets/shaders/68_RTXPathTracing/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 68 --frames 12 --capture
```

检查 `build/validation/68_RTXPathTracing.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `MaxBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 68 --exercise --frames 36 --logs build/validation/options
```
