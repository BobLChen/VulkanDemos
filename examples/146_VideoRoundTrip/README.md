# 146 H.264 单帧编码、解码与误差图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Compare.frag](../assets/shaders/146_VideoRoundTrip/Compare.frag)

生成 256×144 的 NV12 图案。通过专用队列将单个 IDR 帧编码到码流缓冲区，读取有效字节数，再将同一段数据和内联参数交给解码队列。CPU 逐字节比较全部亮度与色度样本。

![146_VideoRoundTrip · Windows · NVIDIA GeForce RTX 4080 · `Source`](../../preview/146_VideoRoundTrip.png)

Windows · NVIDIA GeForce RTX 4080 · `Source`

## 工作原理

一次可验证的往返需要保存原始像素、编码器实际写出的字节数、解码器使用的参数集和解码后的像素。只处理一张独立的 H.264 IDR 图像，可以把帧间依赖排除在外。对原始 NV12 样本计算平均绝对误差，再用 RGB 差值图定位误差集中区域。

**设备准备**　将 [144 号](../144_VideoDecode/README.md)和 [145 号](../145_VideoEncode/README.md)缩小到同一种 H.264 配置。分别确认编码与解码队列，再看 `hostQueryReset` 如何用于管理报告编码结果的查询池。

按执行顺序阅读　[版本与扩展](Demo.cpp#L13-L28) → [查询和启用特性](Demo.cpp#L31-L75) → [准备资源](Demo.cpp#L419-L498) → [录制命令](Demo.cpp#L505-L530)

## 实现步骤

### 1. 建立匹配的会话

[CreateH264Session](Demo.cpp#L359-L417) 分别按编码和解码的用途挑选队列族、图像格式、参考图像格式，并绑定会话内存。填写 H.264 Main 的 SPS 与 PPS，使用逐行 4:2:0 输入。256×144 对应 16×9 个宏块，两个减一字段写为 15 和 8。用同一档次和尺寸依次打开编码与解码会话。 [Demo.cpp · L419–444](Demo.cpp#L419-L444)

### 2. 生成双平面测试图

亮度平面有 256×144 个字节。每个 2×2 像素块再存一对交错的 U、V 字节。用正弦和余弦生成亮度，用横纵渐变生成色度，便于识别交换通道或行距错误。 [Demo.cpp · L445–463](Demo.cpp#L445-L463)

### 3. 区分输出和参考图像

先检查会话的图像与参考格式都是 NV12。编码时建立源图和参考图，解码时依据设备能否分离输出与参考图决定是否共享，再据此选择用途与布局。 [Demo.cpp · L163–181](Demo.cpp#L163-L181)

### 4. 准备参数、查询和队列

编码时把 SPS、PPS 放进会话参数对象。编码查询要求反馈实际写入字节数，解码查询只取完成状态。命令池使用各自会话所属的队列族，查询槽在提交前重置。 [Demo.cpp · L183–236](Demo.cpp#L183-L236)

### 5. 计算两个复制区域

亮度按全分辨率处理，交错色度从字节 36864 开始，分辨率为 128×72。色度平面的一个纹素含两个字节，故两平面合计 55296 字节。上传和回读共用这些区域。 [Demo.cpp · L238–242](Demo.cpp#L238-L242)

```cpp
planes[0].imageSubresource = {VK_IMAGE_ASPECT_PLANE_0_BIT, 0, 0, 1};
planes[0].imageExtent = {w, h, 1};
planes[1].imageSubresource = {VK_IMAGE_ASPECT_PLANE_1_BIT, 0, 0, 1};
planes[1].bufferOffset = samples;
planes[1].imageExtent = {w / 2, h / 2, 1};
```

### 6. 编入一张独立图像

切换视频图像布局，将参考资源挂到编码区间，开始后重置会话。指定一个 I 切片和 IDR 图像，写入目标码流缓冲，关联内联查询，再执行编码命令。 [Demo.cpp · L249–295](Demo.cpp#L249-L295)

### 7. 等待并解释查询

结束视频命令后提交到对应队列并等待。编码结果的第一个字是长度，第二个字是状态。解码结果的第一个字就是状态。编码长度必须大于零且不能超过缓冲容量。 [Demo.cpp · L327–355](Demo.cpp#L327-L355)

### 8. 将有效码流交给解码器

为编码目标和解码输入分别建缓冲，在主机侧仅复制实际有效的字节。然后切换配置链与操作类型，调用同一个处理函数的解码分支。这个往返包含一次主机复制。 [Demo.cpp · L465–471](Demo.cpp#L465-L471)

```cpp
auto encoded = Bitstream(VK_BUFFER_USAGE_VIDEO_ENCODE_DST_BIT_KHR);
Process(true, codec, encoded, source);
auto input = Bitstream(VK_BUFFER_USAGE_VIDEO_DECODE_SRC_BIT_KHR);
std::memcpy(input.cpu, encoded.cpu, m_Length);
codec.pNext = &dec;
codec.videoCodecOperation = VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR;
Process(false, codec, input, decoded);
```

### 9. 解码并拷回样本

解码时内联相同的 SPS 与 PPS，切片从偏移 0 开始。按解码会话要求向上对齐输入范围并复查容量。结束后将输出图像转换为复制源，按两个平面写入回读缓冲。 [Demo.cpp · L299–333](Demo.cpp#L299-L333)

### 10. 算出误差并设定检查条件

对每一个样本先转成有符号整数再作差，累加绝对值并除以总字节数。示例的失败阈值是 12。该平均值同时包含亮度与色度，并按各自的样本数量加权。 [Demo.cpp · L472–481](Demo.cpp#L472-L481)

### 11. 用差值图定位问题

从同一 2×2 块取出共享的色度对，分别将源图与解码图转换成 RGB。差值档在颜色转换后取绝对差，再按滑块放大，因此画面亮度和主机计算的平均误差使用了不同尺度。 [Compare.frag · L29–42](../assets/shaders/146_VideoRoundTrip/Compare.frag#L29-L42)

## 动手验证

在左上角用 `Mode` 切换 `Source`、`Decoded`、`Absolute error`。

切换原图、解码图和绝对误差。Amount 控制误差放大倍率。必须同时获得成功状态、有效码流和不超过 12 的平均绝对误差，才能通过。

本次 Windows 验证记录为 `2429 B / mean error 1.156358`。

**对照实验**　本次编码写出 2429 字节。将 55296 除以 2429，原始样本量约为这段有效码流的 22.8 倍。平均绝对误差为 1.156358，低于本例阈值。换图案或编码设备后应重新测量。

**排查方法**　如果解码失败，优先检查查询状态字段位置、有效长度、对齐后的输入范围及参数集是否对应。若亮度正常却偏色，检查色度起点与交错顺序。单张 IDR 的结果不足以估算连续视频的码率。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 146_VideoRoundTrip
.\build\examples\Release\146_VideoRoundTrip.exe
python tools/validate_examples.py --only 146 --exercise --frames 7 --capture
```

主要接口为 `Vulkan Video / H.264 encode and decode`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 三种视频编码会话与质量等级](../145_VideoEncode/README.md) · [下一例 · 用光流硬件估计位移](../147_OpticalFlow/README.md)
