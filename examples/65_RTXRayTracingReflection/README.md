# 65 反射与材质散射

[全部示例](../README.md) · [上一例](../64_RTXRayTracingSimple/README.md) · [下一例](../66_RTXRayTracingHitGroup/README.md)

在多次反弹路径中加入材质相关的反射，观察不同表面的响应。

![65 · 反射与材质散射 · Windows](../../preview/65_RTXRayTracingReflection.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![65 · 反射与材质散射 · Android](../../preview/65_RTXRayTracingReflection_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

用镜面反射方向代替 64 号围绕法线的随机方向，就能看到周围物体的倒影。粗糙度决定向理想反射加入多少随机扰动。采样数改变估计的稳定程度，粗糙度改变反射本身的清晰程度。

## 实现步骤

### 1. 读取材质粗糙度

从 glTF 材质提取基础颜色和粗糙度因子，保存到材质表。着色器以 `material.params.x` 读取该值，不能把它当作射线反弹次数。 [RTXRayTracingReflectionDemo.cpp · L602–621](RTXRayTracingReflectionDemo.cpp#L602-L621)

### 2. 恢复反射点的属性

按实例和三角形编号恢复顶点、法线和 UV，再选择纹理或常量底色。交点距离随颜色一起写入散射计算，供下一段射线定位。 [closesthit.rchit · L151–168](../assets/shaders/65_RTXRayTracingReflection/closesthit.rchit#L151-L168)

### 3. 扰动镜面方向

先计算 `reflect(direction, normal)`，判断理想反射方向是否处于表面外侧。再加上粗糙度乘随机向量。粗糙度为零时，散射方向就是理想镜面方向。 [closesthit.rchit · L114–124](../assets/shaders/65_RTXRayTracingReflection/closesthit.rchit#L114-L124)

```glsl
RayPayloadInfo Scatter(const vec3 color, float roughness, const vec3 direction, const vec3 normal, const float t, inout uint seed)
{
    const vec3 reflected = reflect(direction, normal);
    const bool isScattered = dot(reflected, normal) > 0;
    const vec4 colorAndDistance = isScattered ? vec4(color, t) : vec4(1, 1, 1, -1);
    const vec4 scatter = vec4(reflected + roughness * RandomInUnitSphere(seed), isScattered ? 1 : 0);

    RayPayloadInfo rayInfo;
    rayInfo.colorAndDistance = colorAndDistance;
    rayInfo.scatterDirection = scatter;
    rayInfo.randomSeed = seed;
```

### 4. 沿反射路径取色

每次追踪后用返回的颜色调制路径贡献。若仍可散射，将原点移至交点并沿新方向继续。未命中时天空颜色也会受之前几次反射颜色的影响。 [raygen.rgen · L48–69](../assets/shaders/65_RTXRayTracingReflection/raygen.rgen#L48-L69)

### 5. 对照移动端近似

手机端在镜面方向和漫反射方向之间按粗糙度平方混合，再单位化得到新方向。比较时关注倒影位置和反射是否随粗糙度变化，两端的随机分布并不相同。 [query.comp · L117–123](../../Android/app/src/main/shaders/rayquery/query.comp#L117-L123)

## 动手验证

与 64 号保持相同的 Seed、采样数和反弹次数，观察房间内的反射和阴影区域。

**对照实验**　取向下的入射向量 (0, −1, 0) 和向上法线 (0, 1, 0)，零粗糙度时反射向量为 (0, 1, 0)。把反弹数设为 1，再提高到 3，观察原先看不到的反射物体。

**排查方法**　亮面突然变黑时检查法线是否反向、入射方向约定是否统一。提高采样后颗粒减少但倒影仍柔和时，先确认材质粗糙度，再判断是否存在寻址错误。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 65_RTXRayTracingReflection
.\build\examples\Release\65_RTXRayTracingReflection.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 65 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingReflectionDemo.cpp)
- [着色器 65_RTXRayTracingReflection](../assets/shaders/65_RTXRayTracingReflection/)
- [raygen.rgen](../assets/shaders/65_RTXRayTracingReflection/raygen.rgen)、[result.vert](../assets/shaders/65_RTXRayTracingReflection/result.vert)、[closesthit.rchit](../assets/shaders/65_RTXRayTracingReflection/closesthit.rchit)、[miss.rmiss](../assets/shaders/65_RTXRayTracingReflection/miss.rmiss)、[result.frag](../assets/shaders/65_RTXRayTracingReflection/result.frag)
- [加速结构与光追同步](../common/RayTracingSync.h) · [场景读取和上传](../common/RayTracingScene.cpp) · [TinyGLTF 上游文档](../common/tinygltf/README.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 65 --frames 12 --capture
```

检查 `build/validation/65_RTXRayTracingReflection.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `NumberOfSamples`（1、2、3）、`NumberOfBounces`（1、2、3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 65 --exercise --frames 36 --logs build/validation/options
```
