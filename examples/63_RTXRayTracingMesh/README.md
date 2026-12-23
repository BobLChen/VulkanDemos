# 63 光追加载 glTF 场景

[全部示例](../README.md) · [上一例](../62_RTXRayTracingBasic/README.md) · [下一例](../64_RTXRayTracingSimple/README.md)

在室内场景中为每条命中射线找到正确的三角形、顶点属性和材质。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 63_RTXRayTracingMesh
.\build\examples\Release\63_RTXRayTracingMesh.exe
```

观察房间内柜子、椅子与墙面的颜色。移动视角检查不同实例之间是否出现纹理错位。

## 代码导读

在 [RTXRayTracingMeshDemo.cpp](RTXRayTracingMeshDemo.cpp) 中查看 `LoadGLTFModel` 和 `PrepareAS`。共享加载器解析 diorama.glb。最近命中着色器根据实例和图元索引取出网格，用重心坐标插值法线与纹理坐标，再读取对应材质。

同一执行组内不同射线可以命中不同模型。动态选择描述符时要声明非一致索引，并启用对应设备功能。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

## 关联文件

- [着色器 63_RTXRayTracingMesh](../assets/shaders/63_RTXRayTracingMesh/)
- [raygen.rgen](../assets/shaders/63_RTXRayTracingMesh/raygen.rgen)、[result.vert](../assets/shaders/63_RTXRayTracingMesh/result.vert)、[closesthit.rchit](../assets/shaders/63_RTXRayTracingMesh/closesthit.rchit)、[miss.rmiss](../assets/shaders/63_RTXRayTracingMesh/miss.rmiss)、[result.frag](../assets/shaders/63_RTXRayTracingMesh/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 63 --frames 12 --capture
```

检查 `build/validation/63_RTXRayTracingMesh.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
