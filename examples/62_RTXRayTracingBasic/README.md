# 62 硬件光追的最小三角形

[全部示例](../README.md) · [上一例](../61_CPURayTracing/README.md) · [下一例](../63_RTXRayTracingMesh/README.md)

用一组三角形几何和三个光追着色阶段展示最小追踪流程。

![62 · 硬件光追的最小三角形 · Windows](../../preview/62_RTXRayTracingBasic.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![62 · 硬件光追的最小三角形 · Android](../../preview/62_RTXRayTracingBasic_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

光栅化从三角形寻找覆盖的像素，光线追踪从每个像素反过来寻找可见的三角形。桌面版只用一个三角形、一个实例和三个着色器组，让加速结构、着色器绑定表和射线负载各自的作用都可以单独检查。

## 实现步骤

### 1. 描述底层几何

将顶点和索引缓冲交给三角形几何结构。顶点计数等于浮点数个数除以 3，步幅为三个 float 的字节数。底层加速结构负责对这份几何求交。 [RTXRayTracingStartBasic.cpp · L408–445](RTXRayTracingStartBasic.cpp#L408-L445)

### 2. 将几何放入场景

把底层结构的句柄、实例变换、掩码和命中记录偏移写入顶层实例数据。只有一个几何实例时命中偏移为 0。射线遍历从顶层加速结构开始。 [RTXRayTracingStartBasic.cpp · L502–529](RTXRayTracingStartBasic.cpp#L502-L529)

### 3. 排列着色器绑定表

从设备报告的组句柄大小和基址对齐算出记录步幅。按射线生成、未命中、最近命中的顺序把三个句柄放入缓冲。句柄占用字节数与记录步幅可能不同。 [RTXRayTracingStartBasic.cpp · L205–223](RTXRayTracingStartBasic.cpp#L205-L223)

### 4. 发出主射线

给像素编号加 0.5 得到像素中心，翻转 Y 后经过逆投影和逆观察矩阵构造世界方向。调用 `traceNV`，等待返回的颜色负载，再写入同一像素的存储图像。 [raygen.rgen · L19–43](../assets/shaders/62_RTXRayTracingBasic/raygen.rgen#L19-L43)

### 5. 将重心坐标变成颜色

硬件返回两个重心分量，第三个由一减去两者之和得到。将三个权重分别乘端点颜色，最小权重接近零时提亮轮廓。没有命中的射线走独立的背景程序。 [closesthit.rchit · L8–15](../assets/shaders/62_RTXRayTracingBasic/closesthit.rchit#L8-L15)

```glsl
vec3 styleHit(vec3 weights)
{
    vec3 c = weights.x * vec3(1.0, 0.38, 0.19) +
             weights.y * vec3(0.17, 0.94, 0.83) +
             weights.z * vec3(0.32, 0.35, 1.0);
    float edge = min(weights.x, min(weights.y, weights.z));
    return mix(vec3(0.88, 0.95, 1.0), c, smoothstep(0.003, 0.007, edge));
}
```

### 6. 对齐派发入口

在 `vkCmdTraceRaysNV` 中使用前面相同的步幅，三个入口分别从 0、1、2 倍步幅开始，派发宽高对应输出图像。随后建立追踪写与显示读取的依赖。 [RTXRayTracingStartBasic.cpp · L631–650](RTXRayTracingStartBasic.cpp#L631-L650)

### 7. 对照真机路径

Android 的计算着色器内联执行光线查询，推进到遍历结束后判断是否有已提交交点。取出重心坐标并调整排列，交给相同的配色公式。 [query.comp · L87–98](../../Android/app/src/main/shaders/rayquery/query.comp#L87-L98)

## 动手验证

观察三角形中心的连续颜色和边界外的背景。对照 2 号理解同一几何如何通过不同管线得到。

**对照实验**　当返回的两个坐标为 (0.2, 0.3)，第三个应为 0.5。沿一条边移动时会有一个分量接近零。对照 2 号的顶点颜色插值，比较光栅化和射线求交怎样得到相似的三色过渡。

**排查方法**　只看到背景时检查顶层实例掩码、相机方向和射线起止距离。能命中却出现错误着色时，检查命中记录相对偏移及其与组顺序的对应。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 62_RTXRayTracingBasic
.\build\examples\Release\62_RTXRayTracingBasic.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 62 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingStartBasic.cpp)
- [着色器 62_RTXRayTracingBasic](../assets/shaders/62_RTXRayTracingBasic/)
- [raygen.rgen](../assets/shaders/62_RTXRayTracingBasic/raygen.rgen)、[result.vert](../assets/shaders/62_RTXRayTracingBasic/result.vert)、[closesthit.rchit](../assets/shaders/62_RTXRayTracingBasic/closesthit.rchit)、[miss.rmiss](../assets/shaders/62_RTXRayTracingBasic/miss.rmiss)、[result.frag](../assets/shaders/62_RTXRayTracingBasic/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 62 --frames 12 --capture
```

检查 `build/validation/62_RTXRayTracingBasic.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
