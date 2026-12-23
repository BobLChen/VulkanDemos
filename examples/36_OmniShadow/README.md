# 36 多视图全向阴影

[全部示例](../README.md) · [上一例](../35_PCFShadow/README.md) · [下一例](../37_CascadedShadow/README.md)

把点光源的六个观察方向同时写到立方体深度图。

![36 · 多视图全向阴影 · Windows](../../preview/36_OmniShadow.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![36 · 多视图全向阴影 · Android](../../preview/36_OmniShadow_Android.png)

</details>

## 工作原理

点光源向所有方向投射阴影，需要覆盖前后左右上下六个方向。多视图渲染把同一批几何送往立方体的六层。每层记录表面到点光的距离，主场景再用方向采样并比较距离，两次计算的单位必须一致。

## 实现步骤

### 1. 建立六个观察方向

六个观察矩阵共用同一个光源位置，分别看向正负 X、Y、Z。配合 90 度、宽高比为 1 的投影，六个方形视图拼成立方体。 [OmniShadowDemo.cpp · L123–155](OmniShadowDemo.cpp#L123-L155)

### 2. 创建分层目标

使用单通道 32 位浮点立方图保存距离，另配立方深度目标用于选出近处表面。开启渲染通道的多视图标志，让六面共享绘制命令。 [OmniShadowDemo.cpp · L213–239](OmniShadowDemo.cpp#L213-L239)

### 3. 用视图编号选择矩阵

`gl_ViewIndex` 决定使用哪一个观察矩阵。顶点阶段另算世界位置到光源的长度，传给片元阶段写入浮点颜色附件。这里存的是插值后的距离。 [Depth.vert · L23–28](../assets/shaders/36_OmniShadow/Depth.vert#L23-L28)

```glsl
void main()
{
    vec4 worldPos = uboMVP.modelMatrix * vec4(inPosition.xyz, 1.0);
    gl_Position   = uboMVP.projectionMatrix * uboMVP.viewMatrix[gl_ViewIndex] * worldPos;
    outLength     = length(uboMVP.position.xyz - worldPos.xyz);
}
```

### 4. 做一次距离测试

从光源指向接收点的向量同时提供长度和方向。单位方向用于查立方图，长度用于与采样值加 Bias 比较。Light Range 另行控制点光的衰减。 [SimpleShadow.frag · L25–34](../assets/shaders/36_OmniShadow/SimpleShadow.frag#L25-L34)

### 5. 在方向周围求平均

将 20 个偏移方向分别乘 Step 后加到查找方向上。每次受光记 1，遮挡记 0，初始累加值为零，结束除以实际采样数 20。 [PCFShadow.frag · L41–47](../assets/shaders/36_OmniShadow/PCFShadow.frag#L41-L47)

```glsl
float shadow = 0.0;
for (int i = 0; i < 20; ++i)
{
    float depth  = texture(shadowMap, lightDir + sampleOffsetDirections[i] * lightParam.bias.y).r;
    shadow += (dist <= depth + lightParam.bias.x) ? 1.0 : 0.0;
}
shadow /= 20.0;
```

## 动手验证

切换 Simple 和 PCF，调整 Light Range，检查光源周围不同方向的投影和立方体面交界。

**对照实验**　20 个方向里有 5 个被遮挡时，可见性是 15 / 20，即 0.75。全部受光时必须恰为 1，全部遮挡时必须为 0。把 Step 调到 0，再与 Simple 对照。

**排查方法**　面与面接缝跳变时检查六个观察矩阵的朝向和投影。整面变亮时，确认读的是浮点距离图，比较使用了相同的世界空间单位。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_KHR_MULTIVIEW_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 36_OmniShadow
.\build\examples\Release\36_OmniShadow.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 36 --frames 12
```

## 关联文件

- [主程序](OmniShadowDemo.cpp)
- [着色器 36_OmniShadow](../assets/shaders/36_OmniShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 36 --frames 12 --capture
```

检查 `build/validation/36_OmniShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 36 --exercise --frames 36 --logs build/validation/options
```
