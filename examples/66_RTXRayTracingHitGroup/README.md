# 66 多个命中组与材质分派

[全部示例](../README.md) · [上一例](../65_RTXRayTracingReflection/README.md) · [下一例](../67_RTXRayTracingMonteCarlo/README.md)

用多组最近命中着色器处理不同类型的表面。

![66 · 多个命中组与材质分派 · Windows](../../preview/66_RTXRayTracingHitGroup.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![66 · 多个命中组与材质分派 · Android](../../preview/66_RTXRayTracingHitGroup_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

一条光追管线可以包含多个最近命中程序。射线命中实例后，根据命中表起点和实例记录偏移选择程序。本例在同一间房内轮流演示透射、固定方向、漫反射和金属反射，重点是程序如何分派。

## 实现步骤

### 1. 装入四个命中程序

除射线生成和未命中外，依次创建 dielectric、diffuse、lambertian、metallic 四个模块。各模块使用一致的负载布局，保证返回后外层循环能读取同一组字段。 [RTXRayTracingHitGroupDemo.cpp · L504–509](RTXRayTracingHitGroupDemo.cpp#L504-L509)

### 2. 将模块组织成组

组 0、1 已留给射线生成和未命中。组 2 至 5 分别是三角形命中组，每组指向一个最近命中阶段。这里不需要自定义图元求交程序。 [RTXRayTracingHitGroupDemo.cpp · L577–607](RTXRayTracingHitGroupDemo.cpp#L577-L607)

### 3. 生成六条记录

用相同的设备对齐规则将六个组句柄写入一张绑定表。派发从第 2 条记录开始寻找命中组，因此实例的偏移只需在 0 至 3 之间变化。 [RTXRayTracingHitGroupDemo.cpp · L399–418](RTXRayTracingHitGroupDemo.cpp#L399-L418)

### 4. 给实例选程序

将实例编号写入实例数据，把 `i % 4` 作为相对命中偏移。它是教学用的循环分派规则，并不从材质文件自动推断玻璃或金属。实例顺序变化也会改变分派结果。 [RTXRayTracingHitGroupDemo.cpp · L899–906](RTXRayTracingHitGroupDemo.cpp#L899-L906)

```cpp
VkGeometryInstance& geometryInstance = geometryInstances[i];
memcpy(geometryInstance.transform, &matrix.m, sizeof(float) * 12);

geometryInstance.instanceId = i;
geometryInstance.mask = 0xFF;
geometryInstance.instanceOffset = i % 4;
geometryInstance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_CULL_DISABLE_BIT_NV;
geometryInstance.accelerationStructureHandle = m_BottomLevelsAS[i].handle;
```

### 5. 检查透射分支

从入射侧决定折射率之比，计算折射方向。出现全反射时反射概率为 1，否则用 Schlick 近似给出概率，随机选择反射或透射路径。 [dielectric.rchit · L117–134](../assets/shaders/66_RTXRayTracingHitGroup/dielectric.rchit#L117-L134)

### 6. 分辨演示分支

名为 diffuse 的桌面模块使用固定的正 X 方向，便于区分命中程序。需要法线附近的随机漫反射时看 `lambertian.rchit`。手机端在计算程序内按分组编号走不同分支。 [diffuse.rchit · L114–122](../assets/shaders/66_RTXRayTracingHitGroup/diffuse.rchit#L114-L122)

## 动手验证

观察同一场景中的不透明、反射和透射表面。改变反弹次数，比较隔着透明表面能看见的细节。

**对照实验**　实例编号 5 的偏移为 1，加上命中表起点 2，落到全表的第 3 号记录，执行 diffuse。实例编号 7 则落到 5 号记录，执行 metallic。按此表核对同一场景的不同表面。

**排查方法**　所有实例都像采用了同一种材质时，检查实例偏移是否被写为零，以及派发时命中表起点是否跳过前两条记录。少一条记录会使后续所有选择发生错位。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 66_RTXRayTracingHitGroup
.\build\examples\Release\66_RTXRayTracingHitGroup.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 66 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingHitGroupDemo.cpp)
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
