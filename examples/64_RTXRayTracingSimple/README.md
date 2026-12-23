# 64 随机采样和多次反弹

[全部示例](../README.md) · [上一例](../63_RTXRayTracingMesh/README.md) · [下一例](../65_RTXRayTracingReflection/README.md)

在室内模型上生成多条随机射线，观察样本数量与噪点的关系。

![64 · 随机采样和多次反弹 · Windows](../../preview/64_RTXRayTracingSimple.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![64 · 随机采样和多次反弹 · Android](../../preview/64_RTXRayTracingSimple_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

每个像素可以发出多条带抖动的主射线，每条路径又可以反弹多次。前者提高对像素范围的采样密度，后者让路径有机会经过更多表面。这里用简单的漫反射散射展示两层循环如何传递状态。

## 实现步骤

### 1. 分配采样参数

NumberOfSamples 控制外层样本数，NumberOfBounces 控制每条路径允许的追踪次数。Seed 参与散射随机序列。桌面端还会逐帧更新另一个用于像素抖动的分量。 [RTXRayTracingSimpleDemo.cpp · L188–225](RTXRayTracingSimpleDemo.cpp#L188-L225)

### 2. 在像素内抖动

分别把两个随机数加到整数像素编号上。用画面尺寸归一化，经相机变换得到射线方向。即使出发点相同，射线穿过像素的位置也会变化。 [raygen.rgen · L23–44](../assets/shaders/64_RTXRayTracingSimple/raygen.rgen#L23-L44)

### 3. 生成下一条方向

取表面法线加单位球内的随机向量作为新方向。把材质色、交点距离、可继续散射的标志和随机状态写进负载，让射线生成阶段决定是否继续。 [closesthit.rchit · L107–118](../assets/shaders/64_RTXRayTracingSimple/closesthit.rchit#L107-L118)

### 4. 推进反弹

将当前颜色乘本次返回的颜色，负距离表示未命中，散射标志关闭时也退出。继续时先用旧方向和距离求出新起点，再换成散射方向。两句的顺序关系到下一个交点。 [raygen.rgen · L55–67](../assets/shaders/64_RTXRayTracingSimple/raygen.rgen#L55-L67)

```glsl
    const vec3 hitColor = rayInfo.colorAndDistance.rgb;
    const float t = rayInfo.colorAndDistance.w;
    const bool isScattered = rayInfo.scatterDirection.w > 0;

    rayColor *= hitColor;

    if (t < 0 || !isScattered) {
        break;
    }

    origin = origin + t * direction;
    direction = rayInfo.scatterDirection.xyz;
}
```

### 5. 先平均再显示

将多条路径的颜色相加后除以样本数，再做显示转换并写入输出图。手机端这类无跨帧累积的场景默认每像素取四个样本，仍能看到随机噪点。 [raygen.rgen · L69–75](../assets/shaders/64_RTXRayTracingSimple/raygen.rgen#L69-L75)

## 动手验证

固定 Seed，逐步增大 NumberOfSamples，再改变 NumberOfBounces。比较墙面噪点、反射层次和帧耗时。

**对照实验**　桌面端设为 4 个样本、3 次反弹，每像素最多发起 12 次追踪，提前未命中时会更少。先固定反弹数提高样本数，再固定样本数增加反弹次数，分别观察噪声和遮挡区域。

**排查方法**　结果随样本数线性变亮时，检查是否遗漏平均。增加采样后噪声完全不变时，检查内循环是否每次重新设置了相同随机状态。固定 Seed 仍可能看到逐帧抖动。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 64_RTXRayTracingSimple
.\build\examples\Release\64_RTXRayTracingSimple.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 64 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingSimpleDemo.cpp)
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
