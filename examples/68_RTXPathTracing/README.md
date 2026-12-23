# 68 路径追踪与多重重要性采样

[全部示例](../README.md) · [上一例](../67_RTXRayTracingMonteCarlo/README.md) · [下一例](../69_TileBasedForwardRendering/README.md)

在室内场景中结合直接光源采样和材质采样估计路径能量。

![68 · 路径追踪与多重重要性采样 · Windows](../../preview/68_RTXPathTracing.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![68 · 路径追踪与多重重要性采样 · Android](../../preview/68_RTXPathTracing_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

一条路径既可以先朝光源采样，也可以按材质选择方向并偶然命中环境光。两种方法可能估计同一份照明。本例用多重重要性采样（MIS）根据两种概率密度分配权重，并用俄罗斯轮盘法控制低贡献长路径的成本。

## 实现步骤

### 1. 确定光源入口

将环境光放在灯光列表开头，场景没有 glTF 灯光时再增加默认方向光。未命中材质几何时，射线程序会检查列表中的环境光并取得对应方向的辐射亮度。 [RTXPathTracingDemo.cpp · L666–681](RTXPathTracingDemo.cpp#L666-L681)

### 2. 判断天空贡献

相机直接看到天空时权重为 1。经历过反弹后，需要同时考虑此前材质方向的概率密度和显式光源采样密度，用 `PowerHeuristic` 给这条到达环境的路径加权。 [raygen.rgen · L58–82](../assets/shaders/68_RTXPathTracing/raygen.rgen#L58-L82)

### 3. 发射阴影射线

根据命中距离更新起点，保存当前材质命中信息。选取光源和采样点，把新射线起点略微推离表面，再用首次命中即终止的标志测试遮挡。阴影射线只回答是否可见。 [raygen.rgen · L93–126](../assets/shaders/68_RTXPathTracing/raygen.rgen#L93-L126)

### 4. 估计直接光

可见时求出光源辐射、材质响应和该方向的材质采样密度。把当前路径权重、材质值、余弦、光源值和 MIS 权重相乘，再除以选出该方向的光源概率密度。 [raygen.rgen · L128–138](../assets/shaders/68_RTXPathTracing/raygen.rgen#L128-L138)

### 5. 沿材质继续

用材质采样获得下一段方向、贡献因子与密度。密度无效或达到反弹上限时停止。继续时更新路径权重，再按表面朝向修正下一条射线的起点。 [raygen.rgen · L143–157](../assets/shaders/68_RTXPathTracing/raygen.rgen#L143-L157)

### 6. 对低能量路径做随机终止

反弹超过四次且最大颜色分量小于 1 时，取一减该分量作为终止概率。幸存路径除以存活概率，让许多样本合起来仍能保留预期贡献。 [raygen.rgen · L160–169](../assets/shaders/68_RTXPathTracing/raygen.rgen#L160-L169)

```glsl
float pathEnergy = max(max(rayThroughput.x, rayThroughput.y), rayThroughput.z);
float energyThreshold = 1.0;
if (pathEnergy < energyThreshold && bounces > 4)
{
    float q = 1.0 - pathEnergy;
    if (RandomSequenceGenerateSample1D(randSequence, sampleIndex) < q) {
        break;
    }
    rayThroughput /= (1.0 - q);
}
```

### 7. 在条件变化时清空历史

相机、MaxBounces 或空格重置都会让下一帧成为新序列的第一帧。桌面端保留线性和，最终显示按有效帧数归一化。手机端使用独立的光线查询着色器。 [RTXPathTracingDemo.cpp · L228–235](RTXPathTracingDemo.cpp#L228-L235)

## 动手验证

先静置观察收敛，再改变 MaxBounces。比较墙角间接光和噪点变化，按空格检查历史是否重置。

**对照实验**　假设路径权重最大分量为 0.25，达到随机终止条件后只有约四分之一继续，幸存路径需要放大四倍。再将 MaxBounces 从 1 调高，观察墙角的间接光如何逐步出现。

**排查方法**　直接照明明显偏亮时检查同一路径是否被两种策略重复计入。阴影射线发出后材质突然改变时，确认主射线的命中数据已在复用负载前保存。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 68_RTXPathTracing
.\build\examples\Release\68_RTXPathTracing.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 68 --frames 12
```

## 关联文件

- [主程序](RTXPathTracingDemo.cpp)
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
