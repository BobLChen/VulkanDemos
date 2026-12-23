# 150 移动片段密度图的高精度区域

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Rate.frag](../assets/shaders/150_DensityOffset/Rate.frag) · [Display.frag](../assets/shaders/150_DensityOffset/Display.frag) · [Reference.frag](../assets/shaders/150_DensityOffset/Reference.frag)

Android 在绘制前上传一张放大的 R8G8 密度图，用子采样颜色附件接收画面。在 vkCmdEndRenderPass2 的扩展结构里传入按设备粒度对齐的偏移。片段着色器从 gl_FragSizeEXT 读取实际覆盖范围。

![150_DensityOffset · Windows · NVIDIA GeForce RTX 4080 · `Center` · 参考画面](../../preview/150_DensityOffset.png)

Windows · NVIDIA GeForce RTX 4080 · `Center` · 参考画面

<details>
<summary>对照 Android 居中、负偏移与正偏移三张实测图</summary>

![150_DensityOffset · Android · Adreno 740 · Center](../../preview/150_DensityOffset_Android.png)

Android · Adreno 740 · Center

![150_DensityOffset · Negative X · −272 px](../../preview/150_DensityOffset_Android_Negative.png)

Negative X · −272 px

![150_DensityOffset · Positive X · +272 px](../../preview/150_DensityOffset_Android_Positive.png)

Positive X · +272 px

三张图分别在第 7、8、9 帧截取。左上角的 Mode 对应当前画面，偏移统计在绘制前生成，会沿用上一帧的数值。图注按当前绘制命令的偏移标记，负偏移图右侧的橙色窄带最容易辨认。

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 150 --exercise --frames 7 --logs build/validation/150-frame7
python tools/validate.py --only 150 --exercise --frames 8 --logs build/validation/150-frame8
python tools/validate.py --only 150 --exercise --frames 9 --logs build/validation/150-frame9
```

</details>

## 工作原理

密度图在比画布更粗的网格上描述期望片元密度。将这张图沿横轴偏移，可以在保持几何和纹理坐标不动的情况下移动精细区域。手机用着色器读出实际片元覆盖大小，再用颜色编码。桌面参考图按公式划分区域，适合帮助理解偏移方向。

**设备准备**　手机端先启用 `fragmentDensityMap`，再用 `fragmentDensityMapOffset` 移动高精度区域。Windows 展示参照结果，比较偏移时要先确认当前平台。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L21) → [查询和启用特性](Demo.cpp#L24-L76) → [准备资源](Demo.cpp#L223-L239) → [录制命令](Demo.cpp#L241-L314)

## 实现步骤

### 1. 计算网格与边缘余量

分别查询密度纹素尺寸和偏移粒度。用向上取整把画布尺寸换成密度图格数。将偏移步长限制为设备粒度的整数倍，再把这个像素距离换成两侧各自需要预留的格数。 [Demo.cpp · L82–96](Demo.cpp#L82-L96)

### 2. 写入两通道密度

根据到中心的加权距离，将密度分为 255、128 和 64 三档。两个通道写入相同的值。水平坐标以扩宽后的图像中心为原点，但用原可见宽度归一化，保持区域尺度。 [Demo.cpp · L97–107](Demo.cpp#L97-L107)

```cpp
std::vector<uint8> values(width * h * 2);
for (uint32 y = 0; y < h; ++y)
{
    for (uint32 x = 0; x < width; ++x)
    {
        float u = (float(x) + .5f - float(width) * .5f) / w, v = (float(y) + .5f) / h - .5f;
        float pipelineState = u * u + v * v * .32f;
        uint8 rate = pipelineState < .02f ? 255 : pipelineState < .058f ? 128 : 64;
        values[(y * width + x) * 2] = values[(y * width + x) * 2 + 1] = rate;
    }
}
```

### 3. 上传并创建子采样目标

将允许偏移的 R8G8 图像作为密度图，复制初始值并转到专用布局。接着建立画布尺寸的 RGBA8 颜色图，附加子采样创建标志，供第一遍写入和第二遍采样。 [Demo.cpp · L109–137](Demo.cpp#L109-L137)

### 4. 组织两个附件

颜色图位于附件 0，需要存储结果。密度图位于附件 1，需要加载已上传的数据。用扩展结构指出密度附件的索引和布局，帧缓冲按相同顺序传入两个视图。 [Demo.cpp · L139–181](Demo.cpp#L139-L181)

### 5. 建立显示通道

第一遍管线匹配刚创建的渲染通道。第二遍使用带子采样标志的线性采样器，将它作为不可变采样器放入绑定，读取子采样颜色图并输出到普通画布。 [Demo.cpp · L188–218](Demo.cpp#L188-L218)

### 6. 提交偏移量

选择零、负步长或正步长作为横向偏移。第一遍绘制后，把一个偏移向量通过子通道结束结构传给 `vkCmdEndRenderPass2`。随后将颜色图转成只读布局，并执行第二遍绘制。 [Demo.cpp · L244–288](Demo.cpp#L244-L288)

### 7. 把实际覆盖范围画出来

将 `gl_FragSizeEXT` 的横纵分量相乘。覆盖一个像素用绿色，至多四个像素用蓝色，更大用橙色。叠加高频环纹，让同一位置的细节变化更容易辨认。 [Rate.frag · L17–20](../assets/shaders/150_DensityOffset/Rate.frag#L17-L20)

```glsl
float rate = float(gl_FragSizeEXT.x * gl_FragSizeEXT.y);
vec3 ink = rate <= 1. ? vec3(.14, .88, .66) : rate <= 4. ? vec3(.21, .49, .94) : vec3(.89, .43, .13);
float wave = cos(length(uv - .5) * 950. - pc.time * 3.);
color = vec4(ink * (.68 + .31 * wave), 1);
```

### 8. 识别桌面参考图

桌面直接在归一化横坐标上加减 0.19，再按距离着色。这个分支不会读取手机的实际片元尺寸，截图中的分区也无需逐像素一致。 [Reference.frag · L16–20](../assets/shaders/150_DensityOffset/Reference.frag#L16-L20)

## 动手验证

在左上角用 `Mode` 切换 `Center`、`Negative X`、`Positive X`。

比较居中、负偏移和正偏移。绿色表示细粒度区域，蓝色与橙色分别表示更粗的覆盖区域。实际片元尺寸由设备选择，色带数量和位置会随设备变化。在 Adreno 740 上，居中时画面主要为绿色。负偏移和正偏移分别使右侧和左侧出现粗粒度区域。桌面版只展示预期的密度分区，面板明确标为 Reference。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Center` | Reference / density zones only | QCOM offset 0 px |
| `Negative X` | Reference / density zones only | QCOM offset -272 px |
| `Positive X` | Reference / density zones only | QCOM offset 272 px |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　展开上方三张 Adreno 740 截图，固定观察左右边缘。偏移从 0 变为 −272 像素时右侧出现橙色区域，改为 +272 像素后粗粒度区域转到左侧。中心环纹提供位置参照。

**排查方法**　若另一台手机显示的色带较少，先核对面板报告的偏移步长，再查看真实片元尺寸。若只看到参考区，确认运行平台和状态文字。排查越界时要把像素偏移换成密度纹素数后再检查边界余量。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 150_DensityOffset
.\build\examples\Release\150_DensityOffset.exe
python tools/validate_examples.py --only 150 --exercise --frames 7 --capture
```

主要接口为 `QCOM_fragment_density_map_offset`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 窗口与无窗口呈现能力](../149_SurfaceQuery/README.md) · [下一例 · 间接计算、复制与进度标记](../151_IndirectCompute/README.md)
