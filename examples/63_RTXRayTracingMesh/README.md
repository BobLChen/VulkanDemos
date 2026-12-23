# 63 光追加载 glTF 场景

[全部示例](../README.md) · [上一例](../62_RTXRayTracingBasic/README.md) · [下一例](../64_RTXRayTracingSimple/README.md)

在室内场景中为每条命中射线找到正确的三角形、顶点属性和材质。

![63 · 光追加载 glTF 场景 · Windows](../../preview/63_RTXRayTracingMesh.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![63 · 光追加载 glTF 场景 · Android](../../preview/63_RTXRayTracingMesh_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

命中复杂场景后，硬件给出实例、图元和重心坐标。要恢复这个位置的颜色，需要沿着实例找到正确的索引缓冲和材质，再用图元编号找到三条顶点记录。本例用房间内多个物件演示这层间接访问。

## 实现步骤

### 1. 还原节点层级

对 glTF 节点读取局部变换和网格引用，递归挂接子节点。父子变换决定物件放在房间的哪里，几何数据和场景实例由此分开。 [RTXRayTracingMeshDemo.cpp · L631–668](RTXRayTracingMeshDemo.cpp#L631-L668)

### 2. 建立资源映射

依次载入纹理、材质和节点相关数据。材质中保留底色纹理编号，没有贴图的表面仍可以回退到材质常量。检查资源表时注意网格编号与纹理编号来自不同数组。 [RTXRayTracingMeshDemo.cpp · L688–695](RTXRayTracingMeshDemo.cpp#L688-L695)

### 3. 按命中恢复三角形

用实例编号查对象记录，取出该对象的缓冲编号，再用图元编号找到三个索引。通过 `nonuniformEXT` 标出不同射线可能访问不同描述符的地方，逐个取回顶点。 [closesthit.rchit · L66–77](../assets/shaders/63_RTXRayTracingMesh/closesthit.rchit#L66-L77)

```glsl
Triangle FetchTriangle(uint geometryIndex, uint faceIndex)
{
    ivec4 object = objects.datas[geometryIndex];

    Face face = indices[nonuniformEXT(object.y)].datas[faceIndex];

    Triangle result;
    result.v0 = vertices[nonuniformEXT(object.y)].datas[face.indices[0]];
    result.v1 = vertices[nonuniformEXT(object.y)].datas[face.indices[1]];
    result.v2 = vertices[nonuniformEXT(object.y)].datas[face.indices[2]];

    return result;
```

### 4. 插值属性

使用重心坐标对三组 UV 和法线分别插值。法线乘世界到对象矩阵线性部分的转置，再单位化。这样不同节点的法线都能在世界空间和光方向比较。 [closesthit.rchit · L80–95](../assets/shaders/63_RTXRayTracingMesh/closesthit.rchit#L80-L95)

### 5. 确定材质并照明

有底色纹理时用插值 UV 和显式层级取样，缺失时使用常量底色。按法线点积添加偏暖的方向光，保留偏冷的环境项，让背光墙面仍可分辨。 [closesthit.rchit · L104–122](../assets/shaders/63_RTXRayTracingMesh/closesthit.rchit#L104-L122)

## 动手验证

观察房间内柜子、椅子与墙面的颜色。移动视角检查不同实例之间是否出现纹理错位。

**对照实验**　在房间中选一块连续的墙面，沿两个相邻三角形的共同边检查纹理。再将相机移到不同实例的交界处，区分合理的材质切换与错误的三角形错位。

**排查方法**　轮廓正确但局部贴图串到其他物体时，从实例编号、对象表、材质编号追到纹理索引。仅旋转过的实例明暗异常时，重点检查法线的变换方向。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 63_RTXRayTracingMesh
.\build\examples\Release\63_RTXRayTracingMesh.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 63 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingMeshDemo.cpp)
- [着色器 63_RTXRayTracingMesh](../assets/shaders/63_RTXRayTracingMesh/)
- [raygen.rgen](../assets/shaders/63_RTXRayTracingMesh/raygen.rgen)、[result.vert](../assets/shaders/63_RTXRayTracingMesh/result.vert)、[closesthit.rchit](../assets/shaders/63_RTXRayTracingMesh/closesthit.rchit)、[miss.rmiss](../assets/shaders/63_RTXRayTracingMesh/miss.rmiss)、[result.frag](../assets/shaders/63_RTXRayTracingMesh/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 63 --frames 12 --capture
```

检查 `build/validation/63_RTXRayTracingMesh.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
