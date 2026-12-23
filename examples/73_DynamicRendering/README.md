# 73 动态渲染与多视口构图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Screen.vert](../assets/shaders/73_DynamicRendering/Screen.vert) · [Sunset.frag](../assets/shaders/73_DynamicRendering/Sunset.frag)

直接通过 VkRenderingInfo 指定附件、清除值和渲染范围。图形管线通过 VkPipelineRenderingCreateInfo 声明格式，山景绘制不需要创建 VkRenderPass 或 VkFramebuffer。

![73_DynamicRendering · Windows · NVIDIA GeForce RTX 4080 · `Panorama`](../../preview/73_DynamicRendering.png)

Windows · NVIDIA GeForce RTX 4080 · `Panorama`

<details>
<summary>查看 Android 真机截图</summary>

![73_DynamicRendering · Android · Adreno 740 · Panorama](../../preview/73_DynamicRendering_Android.png)

Android · Adreno 740 · Panorama

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 73 --exercise --frames 7 --logs build/validation/73-frame7
```

</details>

## 工作原理

一次绘制要回答两个问题。片元最终写入哪种格式，决定管线能否与附件配合。具体写入哪张图、哪一块区域，则可以等到录制命令时决定。这里把同一幅山景画一到三次，只换视口、裁剪矩形和推送常量。三个画面共用一次清屏，因此间隔会露出底色。

## 实现步骤

### 1. 建立山景管线

用 `Layout()` 预留推送常量，向 `Graphics` 提供顶点和片元阶段。没有顶点缓冲，因为只需要一次覆盖整个视口的三角形绘制。 [Demo.cpp · L16–19](Demo.cpp#L16-L19)

### 2. 声明目标格式

注意 `rendering` 如何接到创建信息的 `pNext`。默认路径没有传统渲染通道，颜色格式来自 `raster.formats`。换一张格式相同的图可以沿用管线，改成不同格式则应重新核对兼容性。 [Resources.cpp · L186–193](../common/modern/Resources.cpp#L186-L193)

```cpp
VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
rendering.colorAttachmentCount = uint32(raster.formats.size());
rendering.pColorAttachmentFormats = raster.formats.data();
rendering.depthAttachmentFormat = raster.depth ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_UNDEFINED;
rendering.pNext = raster.pipelineNext;
VkGraphicsPipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
pipeline.renderPass = raster.renderPass;
pipeline.pNext = raster.renderPass ? raster.pipelineNext : &rendering;
```

### 3. 选定本帧附件

`Canvas` 先转入颜色附件布局，再把视图、加载和保存方式写进 `VkRenderingAttachmentInfo`。以整张画布作为渲染范围，只开始一次动态渲染。动态渲染本身不会代办布局转换。 [Lab.cpp · L233–248](../common/modern/Lab.cpp#L233-L248)

### 4. 把画面切成等宽面板

左右端点分别用整数除法算出，避免把舍入误差逐列累加。`Viewport` 同时设定视口与裁剪矩形。计算宽高比时要先扣掉边距，用整窗比例会把太阳压扁。 [Demo.cpp · L26–34](Demo.cpp#L26-L34)

```cpp
const uint32 panels = mode + 1;
const uint32 gap = mode ? uint32(6 + value * 13) : 0;
for (uint32 i = 0; i < panels; ++i) {
    const uint32 left = extent.width * i / panels + gap;
    const uint32 width = extent.width * (i + 1) / panels - left - gap;
    Viewport(cmd, left, gap, width, extent.height - 2 * gap);
    auto params = Params();
    params.aspect = float(width) / (extent.height - 2 * gap);
    params.data[0] = float(i);
```

### 5. 生成覆盖三角形

将三个顶点序号转换为 UV 坐标 (0,0)、(2,0)、(0,2)，再映射到裁剪空间。超出视口的部分会被裁掉，视口内插值得到完整的 0 到 1 坐标。 [Screen.vert · L3–6](../assets/shaders/73_DynamicRendering/Screen.vert#L3-L6)

### 6. 分层绘制夕阳

用校正后的距离画太阳。七层山脊按远近叠加，层号改变频率和移动速度，面板编号改变采样相位及配色。所有面板绘制结束后由 `End` 结束渲染，框架再把画布叠到窗口上。 [Sunset.frag · L26–42](../assets/shaders/73_DynamicRendering/Sunset.frag#L26-L42)

## 动手验证

在左上角用 `Mode` 切换 `Panorama`、`Diptych`、`Triptych`。

在全幅、双联和三联画之间切换，比较不同宽高比下太阳的形状。Amount 同时调节山脊起伏和分隔线宽度。公共代码 Lab::Begin 和 Lab::End 记录动态渲染命令。

**对照实验**　暂停动画，依次选择单幅和三联画。比较同一面板内太阳的水平与垂直直径，再拖动 `Amount`。太阳应保持圆形，山脊与间隙变化。试算三联画中间一格的实际宽高比。

**排查方法**　如果只有第一格正常，先检查每次绘制前是否同时更新了视口、裁剪矩形和推送常量。若前一格被清掉，确认 `Begin` 在循环外。窗口合成仍有传统渲染通道，调试时请定位到山景的绘制。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 73_DynamicRendering
.\build\examples\Release\73_DynamicRendering.exe
python tools/validate_examples.py --only 73 --exercise --frames 7 --capture
```

主要接口为 `vkCmdBeginRendering / EndRendering`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [下一例 · 时间线信号量与同步 2](../74_TimelineSubmission/README.md)
