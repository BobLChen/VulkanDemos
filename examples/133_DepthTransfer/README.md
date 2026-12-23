# 133 线性颜色附件复制到深度图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Height.frag](../assets/shaders/133_DepthTransfer/Height.frag) · [Inspect.frag](../assets/shaders/133_DepthTransfer/Inspect.frag)

先检查 R32_SFLOAT 是否可作线性颜色附件，动态渲染生成高度场。随后把颜色分量原样复制到匹配的 D32_SFLOAT 深度分量，最后从深度视图采样。

![133_DepthTransfer · Windows · NVIDIA GeForce RTX 4080 · `Depth`](../../preview/133_DepthTransfer.png)

Windows · NVIDIA GeForce RTX 4080 · `Depth`

## 工作原理

单通道浮点颜色和浮点深度都可以存储同一个高度值。在本例启用的维护能力下，可以把匹配的颜色分量直接复制到深度分量。先用颜色附件产生标量，再通过深度视图读出，就能分别检查线性图像布局、跨分量复制和深度可视化。

**设备准备**　`linearColorAttachment` 允许使用线性平铺的颜色附件。`maintenance8` 涉及这里的颜色与深度分量复制。分别核对源图的格式支持与目标图的深度子资源。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L58) → [准备资源](Demo.cpp#L60-L108) → [录制命令](Demo.cpp#L110-L166)

## 实现步骤

### 1. 确认格式支持线性渲染

查询 `R32_SFLOAT` 的线性平铺特性，检查线性颜色附件位。图像只需颜色附件和复制源用途。此处的线性描述内存布局，和采样器的过滤设置是两件事。 [Demo.cpp · L60–77](Demo.cpp#L60-L77)

### 2. 查询行距并建深度目标

由子资源布局获取实际 `rowPitch`。另建同尺寸的 `D32_SFLOAT` 图像，允许作为复制目标和采样来源。生成管线输出单通道，显示管线读取深度视图。 [Demo.cpp · L78–106](Demo.cpp#L78-L106)

### 3. 生成有界高度

在 0.5 基线上叠加三个波。振幅绝对值之和为 0.46，所以高度落在 0.04 到 0.96 之间。这个范围便于验证深度读取，且无需额外投影变换。 [Height.frag · L16–19](../assets/shaders/133_DepthTransfer/Height.frag#L16-L19)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1);
float h = .5 + .21 * cos(14. * length(p + vec2(.28, 0)) - pc.time);
h += .15 * sin(18. * length(p - vec2(.31, .12)) + pc.time * .74);
height = h + .1 * sin(13. * p.x + sin(p.y * 8.));
```

### 4. 保留颜色并切换布局

动态渲染将线性图像用作颜色附件，结束时保存结果。接着分别转为复制源和复制目标，深度目标的布局转换显式指定深度方面。 [Demo.cpp · L112–134](Demo.cpp#L112-L134)

### 5. 指定复制的两个方面

源区域选择颜色，目标区域选择深度。两者都从第零级和第零层开始，复制整幅图。这个配对依赖本例的格式与维护特性，不能任意替换成其他颜色格式。 [Demo.cpp · L136–140](Demo.cpp#L136-L140)

```cpp
copy.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
copy.dstSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1};
copy.extent = {m_Extent.width, m_Extent.height, 1};
vkCmdCopyImage(cmd, m_Height, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_Depth->image,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
```

### 6. 解读深度标量

复制完成并把深度图转入只读布局后，从红通道取样。第一档以高度调色，第二档绘制周期等高线，第三档把横纵差分放大后与固定 z 分量一起归一化。 [Inspect.frag · L18–31](../assets/shaders/133_DepthTransfer/Inspect.frag#L18-L31)

## 动手验证

在左上角用 `Mode` 切换 `Depth`、`Contours`、`Slope`。

面板给出真实行间距。切换深度着色、等高线和梯度，确认颜色与深度跨分量复制后的数值保持连续。

本次 Windows 验证记录为 `Linear pitch 5120 B / D32`。

**对照实验**　本次宽度为 1280，每像素 4 字节，紧密排列的一行占 5120 字节，恰好与这次报告相等。其他尺寸可能包含对齐填充。暂停后比较等高线密集处与坡度图变化较大的区域。

**排查方法**　出现格式不支持提示时先查看线性平铺特性。复制结果空白时，依次检查颜色存储操作、目标深度方面以及复制后转入采样布局的屏障。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 133_DepthTransfer
.\build\examples\Release\133_DepthTransfer.exe
python tools/validate_examples.py --only 133 --exercise --frames 7 --capture
```

主要接口为 `KHR_maintenance8 / NV_linear_color_attachment`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 立方体贴图接缝](../132_CubeSeams/README.md) · [下一例 · 多线程提交到同一队列](../134_QueueThreads/README.md)
