# 52 高动态范围后处理

[全部示例](../README.md) · [上一例](../51_Pick/README.md) · [下一例](../53_SSAO/README.md)

串联场景颜色、亮度估计、高亮提取和模糊，最终映射到可显示的颜色范围。

![52 · 高动态范围后处理 · Windows](../../preview/52_HDRPipeline.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![52 · 高动态范围后处理 · Android](../../preview/52_HDRPipeline_Android.png)

</details>

## 工作原理

发光区域的线性亮度可以超过 1。先把它保存在浮点图像里，才能在最后决定高亮应如何压缩。本例分别计算空间上的光晕和整幅图的代表亮度，再用曝光控制色调映射。

## 实现步骤

### 1. 保留高动态范围

源颜色使用四通道半精度浮点格式。着色时用 Intensity 放大场景亮度，给后面的亮区提取和亮度估计保留超过普通显示范围的信号。 [HDRPipelineDemo.cpp · L301–326](HDRPipelineDemo.cpp#L301-L326)

### 2. 提取并扩散高亮

从场景颜色生成亮区图，先横向再纵向模糊。对照 25 号观察两遍卷积，此处还要保留原场景用于最后的曝光计算。 [HDRPipelineDemo.cpp · L620–648](HDRPipelineDemo.cpp#L620-L648)

### 3. 建立亮度金字塔

先准备一张宽高各缩小四倍的单通道浮点图。其余六级按 1、3、9、27、81、243 建立，真正渲染时由大到小执行，最终得到一个亮度值。 [HDRPipelineDemo.cpp · L121–163](HDRPipelineDemo.cpp#L121-L163)

### 4. 从大图归约到一像素

循环从下标 6 走向 0，每轮使用该级的目标和描述符。最终着色器只需从最小图的中心取样，就能用一个标量控制整幅图的曝光。 [HDRPipelineDemo.cpp · L650–665](HDRPipelineDemo.cpp#L650-L665)

### 5. 合并两条路径

先把场景和光晕相加。`EyeAdaption` 将测得亮度与常数 0.2 混合，再用亮度相关因子乘 Exposure，最后送入 ACES 风格的曲线。这里没有跨帧保存亮度历史。 [combine.frag · L33–40](../assets/shaders/52_HDRPipeline/combine.frag#L33-L40)

```glsl
vec4 originColor = texture(originTexture, inUV0);
vec4 bloomColor  = texture(bloomTexture, inUV0);
vec4 luminance  = texture(luminanceTexture, vec2(0.5, 0.5));

vec4 finalColor  = originColor + bloomColor;

float adaptedLumDest = 2 / (max(0.1, 1 + 10 * EyeAdaption(luminance.x)));
finalColor.xyz = ACESFilm((adaptedLumDest * paramData.intensity.y * finalColor).xyz);
```

## 动手验证

切换 Debug 查看中间结果，再调整 Exposure 和 Intensity，比较蓝色与橙色发光区域。

**对照实验**　固定 Intensity，只改变 Exposure，观察最终图像。再固定曝光，提升 Intensity 并查看亮区中间图。后者会改变进入模糊与亮度归约的信号，两个控件不会完全等价。

**排查方法**　高光一开始就变白时核对源附件格式。全屏忽亮忽暗时查看最后的 1×1 亮度以及各级采样顺序。仅光圈边缘拉长时检查横纵模糊的输入尺寸。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 52_HDRPipeline
.\build\examples\Release\52_HDRPipeline.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 52 --frames 12
```

## 关联文件

- [主程序](HDRPipelineDemo.cpp)
- [早期版本的操作动画](../../preview/52_HDRPipelines.gif)
- [着色器 52_HDRPipeline](../assets/shaders/52_HDRPipeline/)

## 单例验证

```powershell
python tools/validate_examples.py --only 52 --frames 12 --capture
```

检查 `build/validation/52_HDRPipeline.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 52 --exercise --frames 36 --logs build/validation/options
```
