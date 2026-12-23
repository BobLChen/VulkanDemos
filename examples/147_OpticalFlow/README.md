# 147 用光流硬件估计位移

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Motion.frag](../assets/shaders/147_OpticalFlow/Motion.frag)

用相差 8 像素的两幅 512×288 灰度图驱动 NV 光流队列。每个 4×4 区域返回一组带 5 位小数的有符号位移，读回后统计水平分量的中位数。

![147_OpticalFlow · Windows · NVIDIA GeForce RTX 4080 · `Input`](../../preview/147_OpticalFlow.png)

Windows · NVIDIA GeForce RTX 4080 · `Input`

## 工作原理

光流估计的是输入图像中一块纹理在参考图像里的位移。先人为平移已知距离，就能得到独立于算法输出的参照。低纹理区域和图像回绕处可能出现离群值，因此用整个向量场的水平分量中位数检查主运动，再通过箭头检查局部方向。

**设备准备**　启用 `opticalFlow` 后，继续筛选支持光流任务的队列与图像格式。把前后两帧和输出向量绑定到各自的位置，再检查位移方向。

按执行顺序阅读　[版本与扩展](Demo.cpp#L12-L21) → [查询和启用特性](Demo.cpp#L24-L51) → [准备资源](Demo.cpp#L75-L229) → [录制命令](Demo.cpp#L231-L256)

## 实现步骤

### 1. 确认队列和格式

支持 4×4 输出网格且图像尺寸在设备范围内才继续。由于上传、估计和回读共用一个队列族，要求它同时具备光流与传输能力。输入检查 R8，输出检查双分量有符号定点格式。 [Demo.cpp · L77–102](Demo.cpp#L77-L102)

### 2. 建立三张图像

两张灰度图保持 512×288，向量图缩小到 128×72。会话指定网格和性能档位，再依次绑定输入、参考、向量视图。输入顺序决定如何解释位移方向。 [Demo.cpp · L106–142](Demo.cpp#L106-L142)

### 3. 合成有已知位移的图像

圆形亮区提供大轮廓，周期波纹和小扰动提供局部细节。把第一张图的每一个值抄到参考图右侧 8 像素的位置，超出右边界时从左边重新开始。 [Demo.cpp · L145–157](Demo.cpp#L145-L157)

```cpp
std::vector<uint8> pair(2 * w * h);
for (int y = 0; y < int(h); ++y)
{
    for (int x = 0; x < int(w); ++x)
    {
        int dx = x - int(w / 2), dy = y - int(h / 2);
        int level = (dx * dx + dy * dy < 97 * 97) ? 164 : 58;
        pair[y * w + x] =
            uint8(level + int(25 * std::sin(x * .19 + y * .12)) + int(24 * std::cos(y * .29 - x * .095)) +
                  int((uint32(x * 97 + y * 53) * 2654435761u) >> 27));
        pair[w * h + y * w + (x + 8) % w] = pair[y * w + x];
    }
}
```

### 4. 执行一次独立估计

用同一个上传缓冲的两个偏移填入灰度图。将全部图像转入通用布局，关闭时间提示，再执行光流操作。把输出按网格尺寸复制回主机可读的缓冲。 [Demo.cpp · L178–199](Demo.cpp#L178-L199)

### 5. 从定点数恢复像素值

队列完成后把结果当作交错的有符号 16 位数。取所有偶数位置的水平分量，使用 `nth_element` 选取排序后位于总数一半的元素。五位小数意味着像素值等于原整数除以 32。 [Demo.cpp · L204–214](Demo.cpp#L204-L214)

```cpp
MODERN_CHECK(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE));
MODERN_CHECK(vkQueueWaitIdle(queue));
auto* vectors = static_cast<int16_t*>(result->mapped);
std::vector<int> dx(total);
for (uint32 i = 0; i < total; ++i)
{
    dx[i] = vectors[2 * i];
}
std::nth_element(dx.begin(), dx.begin() + total / 2, dx.end());
m_Median = dx[total / 2];
m_Stats = "Median X " + std::to_string(float(m_Median) / 32.f) + " px / shift 8";
```

### 6. 将向量画成箭头

由当前像素除以 4 找到向量索引，分别进行有符号位域提取。把局部绘图坐标投影到向量方向和垂直方向，再用长度限定箭身和箭头。24 像素的绘图周期与估计网格独立。 [Motion.frag · L29–42](../assets/shaders/147_OpticalFlow/Motion.frag#L29-L42)

### 7. 理解验收边界

检查的是水平中位数的绝对值，容差一个像素。这个条件允许水平符号相反，也没有逐项验证竖直分量。检查方向仍需对照原图、参考图和箭头。 [Demo.cpp · L258–260](Demo.cpp#L258-L260)

## 动手验证

在左上角用 `Mode` 切换 `Input`、`Reference`、`Flow`。

比较原图、参考图和箭头覆盖图。验收要求水平位移中位数的绝对值与 8 像素相差不超过 1 像素。

本次 Windows 验证记录为 `Median X 8.000000 px / shift 8`。

**对照实验**　向量场有 128×72 = 9216 项，每项 4 字节，占 36864 字节。若水平原始值为 256，换算为 +8 像素，正好与本次实测一致。找一处圆边，对照前两档确认平移方向。

**排查方法**　若位移放大 32 倍，先查定点换算。若负位移变成很大的正数，检查提取前是否按有符号类型解释。若只有边缘偏差明显，先考虑人为回绕造成的匹配歧义。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 147_OpticalFlow
.\build\examples\Release\147_OpticalFlow.exe
python tools/validate_examples.py --only 147 --exercise --frames 7 --capture
```

主要接口为 `NV_optical_flow / signed 10.5 vectors`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · H.264 单帧编码、解码与误差图](../146_VideoRoundTrip/README.md) · [下一例 · GPU 解压与间接命令](../148_GDeflate/README.md)
