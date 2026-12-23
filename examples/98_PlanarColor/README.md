# 98 双平面 4:4:4 色彩转换

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Chroma.frag](../assets/shaders/98_PlanarColor/Chroma.frag)

创建双平面的 4:4:4 图像，两个平面均为全分辨率。分别上传亮度和交错的两路色度，并绑定使用不同标准的不可变转换采样器。创建图像前先查询内存需求。

![98_PlanarColor · Windows · NVIDIA GeForce RTX 4080 · `BT.601`](../../preview/98_PlanarColor.png)

Windows · NVIDIA GeForce RTX 4080 · `BT.601`

## 工作原理

双平面 4:4:4 表示每个像素都有一个亮度值和一对色度值，两张平面的宽高相同。采样器负责将这些分量转换为 RGB。本例保持图像内容、采样坐标和范围不变，仅改变转换模型，因此可以把颜色差别归因于转换系数。

**设备准备**　`samplerYcbcrConversion` 允许在采样时转换颜色。创建转换对象后，跟踪同一个对象怎样关联到采样器和图像视图。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L16) → [查询和启用特性](Demo.cpp#L19-L43) → [准备资源](Demo.cpp#L47-L120) → [录制命令](Demo.cpp#L122-L163)

## 实现步骤

### 1. 先做容量规划

确认双平面格式支持最优平铺采样。用完整的图像创建描述先调用 `vkGetDeviceImageMemoryRequirements`，得到设备要求的大小后再实际创建图像。这个数可以包含实现相关的对齐开销。 [Demo.cpp · L49–69](Demo.cpp#L49-L69)

### 2. 排列两个平面

前 256×256 字节是棋盘状亮度。其后每像素写入交错的两路色度，分别随 x、y 增长。原始输入量为 65536 + 131072 = 196608 字节，可以与面板的内存需求比较。 [Demo.cpp · L70–81](Demo.cpp#L70-L81)

```cpp
std::vector<uint8> data(n * n * 3);
for (uint32 y = 0; y < n; ++y)
{
    for (uint32 x = 0; x < n; ++x)
    {
        const int i = y * n + x;
        data[i] = uint8(88 + (x / 32 % 2) * 29 + (y / 32 % 2) * 34);
        data[n * n + i * 2] = uint8(x);
        data[n * n + i * 2 + 1] = uint8(y);
    }
}
m_Source = NewBuffer(data.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, data.data());
```

### 3. 创建三种转换

对 601、709、2020 分别创建转换对象。按格式能力选择色度采样位置。三者共用同一张底层图像，因此切换标准时不必改写源数据。 [Demo.cpp · L82–98](Demo.cpp#L82-L98)

### 4. 匹配视图和采样器

将同一转换信息用于对应的采样器和图像视图，把采样器作为不可变采样器放入布局。三档各自保留集合、布局和管线，避免把不同转换的对象交叉使用。 [Demo.cpp · L100–118](Demo.cpp#L100-L118)

### 5. 按平面提交复制

两个区域分别选择 PLANE_0 和 PLANE_1，缓冲偏移是 0 和 65536。两者范围都是 256×256。本例为 4:4:4，色度平面不应按 4:2:0 习惯缩小。 [Demo.cpp · L127–137](Demo.cpp#L127-L137)

```cpp
VkBufferImageCopy planes[2] = {};
for (uint32 i = 0; i < 2; ++i)
{
    planes[i].bufferOffset = n * n * i;
    planes[i].imageSubresource = {
        VkImageAspectFlags(i ? VK_IMAGE_ASPECT_PLANE_1_BIT : VK_IMAGE_ASPECT_PLANE_0_BIT), 0, 0, 1};
    planes[i].imageExtent = {n, n, 1};
}
vkCmdCopyBufferToImage(cmd, m_Source->buffer, m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 2, planes);
Transition(cmd, m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
```

### 6. 比较转换结果

片元着色器旋转并缩放坐标，调用普通的 `texture` 读取转换后的结果。无需在 GLSL 中逐像素拼接两个平面。切换模式时由 C++ 成套替换对应对象。 [Chroma.frag · L13–20](../assets/shaders/98_PlanarColor/Chroma.frag#L13-L20)

## 动手验证

在左上角用 `Mode` 切换 `BT.601`、`BT.709`、`BT.2020`。

暂停后切换三种转换标准，比较棋盘上尤其是绿色区域的变化。

本次 Windows 验证记录为 `2 full planes / 192 KB`。

**对照实验**　暂停旋转并选择同一个色块，在三种标准间切换。比较中心色度接近中性的位置与四角的变化幅度。再根据面板大小判断图像内存和原始数组大小是否一致。

**排查方法**　棋盘正常但颜色异常时先核对两路色度的顺序和第二平面的字节偏移。若验证层指出转换不匹配，再核对不可变采样器、图像视图和本次使用的集合布局。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 98_PlanarColor
.\build\examples\Release\98_PlanarColor.exe
python tools/validate_examples.py --only 98 --exercise --frames 7 --capture
```

主要接口为 `Y′CbCr 4:4:4 / maintenance4`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 低位宽纹理与 HDR 块压缩](../97_TextureFormats/README.md) · [下一例 · 浮点运算约束与分支提示](../99_FloatControls/README.md)
