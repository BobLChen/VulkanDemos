# 67 蒙特卡洛逐帧累积

[全部示例](../README.md) · [上一例](../66_RTXRayTracingHitGroup/README.md) · [下一例](../68_RTXPathTracing/README.md)

对四个角色所在场景持续采样，让静止画面逐渐收敛。

![67 · 蒙特卡洛逐帧累积 · Windows](../../preview/67_RTXRayTracingMonteCarlo.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![67 · 蒙特卡洛逐帧累积 · Android](../../preview/67_RTXRayTracingMonteCarlo_Android.png)

手机上通过 [KHR 光线查询](../../Android/app/src/main/shaders/rayquery/query.comp) 实现本例。桌面版使用 NV 光追管线，两个平台的场景、采样和着色可能不同。

</details>

## 工作原理

蒙特卡洛积分用随机样本估计许多方向共同产生的光照。更常抽到的方向要按采样概率密度校正，才不会因为采样偏好而额外变亮。这里还把静止画面的多帧结果相加，在显示时除以有效帧数。

## 实现步骤

### 1. 计算混合概率密度

漫反射分支的选择概率为 `0.5 × (1 - metallic)`，镜面分支取剩余比例。分别计算两种分布在当前方向上的密度，再按分支概率加权。用于校正的是混合后的总密度。 [closesthit.rchit · L147–161](../assets/shaders/67_RTXRayTracingMonteCarlo/closesthit.rchit#L147-L161)

### 2. 随机生成新方向

用材质参数和随机数决定采样分支。漫反射在法线周围取样，镜面路径考虑表面粗糙度和半角向量。采样函数与上一段的密度函数必须描述同一个分布。 [closesthit.rchit · L164–196](../assets/shaders/67_RTXRayTracingMonteCarlo/closesthit.rchit#L164-L196)

### 3. 估计样本贡献

计算反射函数 BRDF，乘入射方向与法线夹角余弦的绝对值，再除以概率密度。密度无效时返回零贡献并终止这条路径，避免向累积图写入无穷值。 [closesthit.rchit · L233–250](../assets/shaders/67_RTXRayTracingMonteCarlo/closesthit.rchit#L233-L250)

### 4. 分清两次平均

先把本帧多条路径的总颜色除以每像素样本数。只有历史有效时才读取图像中已有的线性颜色和，再把本帧均值加进去。存储图里的值会随帧数增长。 [raygen.rgen · L73–83](../assets/shaders/67_RTXRayTracingMonteCarlo/raygen.rgen#L73-L83)

```glsl
    pixelColor += rayColor;
}

pixelColor = pixelColor / NumberOfSamples;

// Accumulate linear radiance. A new history has no previous contents.
if (cameraParam.param.x < 1.0) {
    pixelColor += imageLoad(image, ivec2(gl_LaunchIDNV.xy)).rgb;
}

imageStore(image, ivec2(gl_LaunchIDNV.xy), vec4(pixelColor, 1.0));
```

### 5. 判断历史是否还能使用

第一帧、相机变换变化、样本数或反弹次数变化，以及桌面端按下空格都会使历史失效。重置帧从 1 开始计数，防止新旧视角被混在一起。 [RTXRayTracingMonteCarloDemo.cpp · L185–191](RTXRayTracingMonteCarloDemo.cpp#L185-L191)

```cpp
const bool resetHistory = m_FrameCount.x == 0.0f ||
    m_ViewCamera.GetTransform() != previousView ||
    previousSettings.x != m_CameraParam.samplesAndSeed.x ||
    previousSettings.y != m_CameraParam.samplesAndSeed.y ||
    InputManager::IsKeyDown(KeyboardType::KEY_SPACE);
m_CameraParam.param.x = resetHistory ? 1.0f : 0.0f;
m_FrameCount.x = resetHistory ? 1.0f : m_FrameCount.x + 1.0f;
```

### 6. 显示收敛过程

把累积图除以至少为 1 的有效帧数，随后进行显示转换和边缘亮度调节。后两步只影响画面输出，不参与下一帧的线性累积。 [result.frag · L14–20](../assets/shaders/67_RTXRayTracingMonteCarlo/result.frag#L14-L20)

### 7. 对照手机历史

手机端在计算程序中将旧的显示值平方还原，再用 `1 / (history + 1)` 作为新样本权重更新平均值。这里直接保存逐步平均的结果，与桌面端存储总和的含义不同。 [query.comp · L164–179](../../Android/app/src/main/shaders/rayquery/query.comp#L164-L179)

## 动手验证

静置数秒观察噪点减少。移动相机或修改 NumberOfSamples 与 NumberOfBounces，检查旧轮廓是否消失。空格可重置历史。

**对照实验**　假设连续两帧线性灰度为 0.2 和 0.6，桌面图保存 0.8，显示前除以 2 得 0.4。第三帧移动相机后若得到 0.3，新平均应直接从 0.3 开始。

**排查方法**　静止时越来越亮，先核对帧计数和除法。移动后出现重影，检查相机或采样条件变化时是否同时重置了累积标志和计数。截图只有有限帧数，暗面保留少量颗粒是正常现象。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_NV_RAY_TRACING_EXTENSION_NAME`、`VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME`、`VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 67_RTXRayTracingMonteCarlo
.\build\examples\Release\67_RTXRayTracingMonteCarlo.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 67 --frames 12
```

## 关联文件

- [主程序](RTXRayTracingMonteCarloDemo.cpp)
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
