# 86 主机与最优平铺图像直接拷贝

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Host.frag](../assets/shaders/86_HostImageCopy/Host.frag)

通过主机指针直接上传到最优平铺图像，用相反方向的拷贝读回并逐字节比较。通过格式特性 2 查询主机传输能力，用 mapMemory2 写入颜色系数。

![86_HostImageCopy · Windows · NVIDIA GeForce RTX 4080 · `Atlas`](../../preview/86_HostImageCopy.png)

Windows · NVIDIA GeForce RTX 4080 · `Atlas`

## 工作原理

最优平铺图像的物理排列由驱动决定。主机图像拷贝让应用提供线性的像素数组和逻辑区域，由实现完成两种表示之间的转换。这里把数据上传后立即反向复制，先验证字节是否无损，再单独用采样管线展示结果。这样能区分传输错误与显示变换。

**设备准备**　`hostImageCopy` 允许主机直接发起图像复制。还要检查目标格式能否做主机传输，并核对上传和读回时的图像布局。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L48) → [准备资源](Demo.cpp#L50-L137) → [录制命令](Demo.cpp#L139-L164)

## 实现步骤

### 1. 查询格式并创建图像

除了 Vulkan 1.4 的 `hostImageCopy`，还要从格式属性里确认 RGBA8 在最优平铺下有主机传输能力。创建图像时同时声明主机传输和采样用途，随后以主机接口将其转入 GENERAL。 [Demo.cpp · L52–67](Demo.cpp#L52-L67)

### 2. 生成容易查错的纹理

256×256 个像素的红通道来自坐标异或，绿通道来自坐标平均。行错位时图案就会明显改变。把数组地址、颜色子资源及完整范围写入拷贝结构，调用 `vkCopyMemoryToImage`。 [Demo.cpp · L68–86](Demo.cpp#L68-L86)

### 3. 反向读回

使用相同层、范围和布局，把图像拷到独立的 `dst` 数组。`src == dst` 核对所有像素，共 256 × 256 × 4 = 262144 字节。最终的 `CheckResult` 直接检查该比较结果。 [Demo.cpp · L87–97](Demo.cpp#L87-L97)

```cpp
VkImageToMemoryCopy read{VK_STRUCTURE_TYPE_IMAGE_TO_MEMORY_COPY};
read.pHostPointer = dst.data();
read.imageSubresource = upload.imageSubresource;
read.imageExtent = upload.imageExtent;
VkCopyImageToMemoryInfo download{VK_STRUCTURE_TYPE_COPY_IMAGE_TO_MEMORY_INFO};
download.srcImage = image->image;
download.srcImageLayout = VK_IMAGE_LAYOUT_GENERAL;
download.regionCount = 1;
download.pRegions = &read;
MODERN_CHECK(MODERN_DEVICE(vkCopyImageToMemory)(m_Device, &download));
m_Exact = src == dst;
```

### 4. 切换到只读采样布局

主机拷贝结束后更新布局，再用 `vkGetImageSubresourceLayout2` 配合主机拷贝尺寸结构查询子资源。该查询值和设备内存分配总量有不同用途，不能混用。 [Demo.cpp · L98–106](Demo.cpp#L98-L106)

### 5. 区分图像拷贝和缓冲映射

`vkMapMemory2` 映射的是另一个 16 字节常量缓冲。写入四个增益分量后解除映射。图像与常量分别占用绑定 0 和 1，后续绘制不必每帧重复上传。 [Demo.cpp · L107–125](Demo.cpp#L107-L125)

### 6. 对照三种采样坐标

首档读取原坐标。万花筒模式按扇区折叠极角，再按滑块调整半径。放大档把坐标压缩到原范围的 13% 并移动中心。三种结果都乘以同一组增益。 [Host.frag · L21–32](../assets/shaders/86_HostImageCopy/Host.frag#L21-L32)

## 动手验证

在左上角用 `Mode` 切换 `Atlas`、`Kaleidoscope`、`Magnify`。

查看上传图案及万花筒效果，Exact round trip 表示全部像素一致。面板还显示主机原样拷贝所需字节数。

本次 Windows 验证记录为 `Exact round trip / 262144 bytes`。

**对照实验**　先确认面板显示 Exact round trip，再切换三档。放大时局部图案会变化，读回结果不会改变。若想定位字节差异，可在数组比较处设断点，用首个不等元素的下标除以 256 求行号，取余求列号。

**排查方法**　设备功能为真但示例提前退出时，先查格式的最优平铺标志。若字节一致而颜色偏暗，检查常量增益与纹理坐标，避免把着色器主动修改的结果误判为拷贝错误。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 86_HostImageCopy
.\build\examples\Release\86_HostImageCopy.exe
python tools/validate_examples.py --only 86 --exercise --frames 7 --capture
```

主要接口为 `Vulkan 1.4 / hostImageCopy + mapMemory2`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 动态渲染内的局部读取](../85_LocalRead/README.md) · [下一例 · 推送描述符和维护扩展 6](../87_PushDescriptors/README.md)
