# 62 硬件光追的最小三角形

[全部示例](../README.md) · [上一例](../61_CPURayTracing/README.md) · [下一例](../63_RTXRayTracingMesh/README.md)

用一组三角形几何和三个光追着色阶段展示最小追踪流程。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 62_RTXRayTracingBasic
.\build\examples\Release\62_RTXRayTracingBasic.exe
```

观察三角形中心的连续颜色和边界外的背景。对照 2 号理解同一几何如何通过不同管线得到。

## 代码导读

在 [RTXRayTracingStartBasic.cpp](RTXRayTracingStartBasic.cpp) 中查看 `PrepareAS` 和 `PrepareShaderBindingTab`。先建立底层几何和顶层实例加速结构，再用着色器绑定表连接射线生成、未命中和最近命中阶段。最近命中阶段用重心坐标输出颜色。

加速结构的 vertexCount 计量顶点，vertexStride 计量字节。结果图像写入后要同步到片元采样。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`。

## 关联文件

- [着色器 62_RTXRayTracingBasic](../assets/shaders/62_RTXRayTracingBasic/)
- [raygen.rgen](../assets/shaders/62_RTXRayTracingBasic/raygen.rgen)、[result.vert](../assets/shaders/62_RTXRayTracingBasic/result.vert)、[closesthit.rchit](../assets/shaders/62_RTXRayTracingBasic/closesthit.rchit)、[miss.rmiss](../assets/shaders/62_RTXRayTracingBasic/miss.rmiss)、[result.frag](../assets/shaders/62_RTXRayTracingBasic/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 62 --frames 12 --capture
```

检查 `build/validation/62_RTXRayTracingBasic.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
