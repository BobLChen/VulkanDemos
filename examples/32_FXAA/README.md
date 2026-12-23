# 32 屏幕空间快速近似抗锯齿

[全部示例](../README.md) · [上一例](../31_MSAA/README.md) · [下一例](../33_InstanceDraw/README.md)

在离屏球体图像上执行 FXAA，从最终像素亮度估计边缘。

![32 · 屏幕空间快速近似抗锯齿 · Windows](../../preview/32_FXAA.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![32 · 屏幕空间快速近似抗锯齿 · Android](../../preview/32_FXAA_Android.png)

</details>

## 工作原理

FXAA 从已经画好的颜色图推断边缘。先用附近像素估计亮度反差，跳过变化小的区域，再估计边缘方向和需要挪动的采样位置。它能处理颜色形成的轮廓，但无法恢复原图里彻底漏掉的细线。

## 实现步骤

### 1. 保留原始画面

为线球准备可采样的离屏目标。与 31 号对照，这条路径把工作放到光栅化之后，滤镜的输入是一张颜色图。 [FXAADemo.cpp · L358–388](FXAADemo.cpp#L358-L388)

### 2. 建立比较组

原图、默认、快速、高质量和最高质量五条路径共用 `sourceTexture`。以 None 为参照，比较其他预设增加的边缘处理。不同预设由各自的片元程序实现。 [FXAADemo.cpp · L296–348](FXAADemo.cpp#L296-L348)

### 3. 排除低对比区域

计算局部最大和最小亮度之差，再把相对阈值与绝对下限取大。若变化低于这个门槛，就不必继续搜索。此预设用绿色分量近似亮度。 [FXAA_Default.frag · L682–687](../assets/shaders/32_FXAA/FXAA_Default.frag#L682-L687)

```glsl
FxaaFloat rangeMax = max(maxWN, maxESM);
FxaaFloat rangeMin = min(minWN, minESM);
FxaaFloat rangeMaxScaled = rangeMax * fxaaQualityEdgeThreshold;
FxaaFloat range = rangeMax - rangeMin;
FxaaFloat rangeMaxClamped = max(fxaaQualityEdgeThresholdMin, rangeMaxScaled);
FxaaBool earlyExit = range < rangeMaxClamped;
```

### 4. 确定搜索方向

对横、纵方向的变化做比较，确定沿哪条轴搜索边缘两端，以及向哪一侧偏移。通过画面尺寸的倒数把一个像素换算成 UV 步长。 [FXAA_Default.frag · L727–758](../assets/shaders/32_FXAA/FXAA_Default.frag#L727-L758)

### 5. 合成最终偏移

根据跨度是否有效保留几何边缘偏移，再与亚像素修正量取大。水平方向的边缘改变采样 Y，竖直方向的边缘改变采样 X，最后重新采样原图。 [FXAA_Default.frag · L984–991](../assets/shaders/32_FXAA/FXAA_Default.frag#L984-L991)

## 动手验证

打开 Auto Spin，逐项切换 Quality，观察斜线连续性和细节锐度。与 31 号比较。

**对照实验**　暂停旋转，在赤道处找一条孤立的斜线，在极点处找几条紧邻的细线。切换 None 和 Best，分别比较断点和细节。再开启旋转，看静止时的改善能否保持。

**排查方法**　全图明显发糊时检查传入的是纹理宽高的倒数还是宽高本身。边缘完全无变化时，检查 `Quality` 选择的材质是否在全屏阶段真正绑定。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 32_FXAA
.\build\examples\Release\32_FXAA.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 32 --frames 12
```

## 关联文件

- [主程序](FXAADemo.cpp)
- [早期版本的操作动画](../../preview/30_FXAA.gif)
- [着色器 32_FXAA](../assets/shaders/32_FXAA/)

## 单例验证

```powershell
python tools/validate_examples.py --only 32 --frames 12 --capture
```

检查 `build/validation/32_FXAA.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）、`Quality`（0 至 4）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 32 --exercise --frames 36 --logs build/validation/options
```
