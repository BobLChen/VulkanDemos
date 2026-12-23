# 148 GPU 解压与间接命令

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Rows.frag](../assets/shaders/148_GDeflate/Rows.frag)

构造一个固定霍夫曼码的 GDeflate 数据块。32 路各写入一个字面量和一组长度、距离，后续用直接或间接命令解压。格式依据 [GDeflate 位流说明](https://github.com/microsoft/DirectStorage/blob/main/GDeflate/GDeflate/README.md) 和 [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951.html)。

![148_GDeflate · Windows · NVIDIA GeForce RTX 4080 · `EXT direct`](../../preview/148_GDeflate.png)

Windows · NVIDIA GeForce RTX 4080 · `EXT direct`

## 工作原理

将一行 32 字节的图案重复 129 次，第一行给出字面量，后面就可以用距离 32 的重复匹配表示。这个特制输入有简单的逐字节参考公式，适合验证不同命令能否解出相同数据。它只构造这一种固定码表的数据块，范围小于通用压缩器。

**设备准备**　`memoryDecompression` 允许提交解压工作，`bufferDeviceAddress` 提供压缩数据和输出空间的地址。对照两端长度，先算出解压应得到的总字节数。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L20) → [查询和启用特性](Demo.cpp#L23-L66) → [准备资源](Demo.cpp#L105-L140) → [录制命令](Demo.cpp#L142-L189)

## 实现步骤

### 1. 定义可重算的字节序列

对编号先取模 32，再用乘法和取模生成小于 139 的字节。这样每一行完全相同。另一个函数按指定位数逐位倒序，为后面写入固定霍夫曼码做准备。 [Demo.cpp · L71–84](Demo.cpp#L71-L84)

### 2. 为三十二路分别写码

先清空 96 个字。每路写入一个字面量，长度符号 280 加额外值 13 得到 128，距离符号 9 加额外值 7 得到 32。第 0 路还要腾出低三位存放块头。 [Demo.cpp · L90–102](Demo.cpp#L90-L102)

```cpp
for (uint32 i = 0; i < 96; ++i)
{
    words[i] = 0;
}
for (uint32 i = 0; i < 32; ++i)
{
    uint32 code = Reverse(48 + Byte(i), 8);
    code |= Reverse(192, 8) << 8; // Length symbol 280
    code |= 13u << 16; // 115 + 13
    code |= Reverse(9, 5) << 20; // Distance symbol 9
    code |= 7u << 25; // 25 + 7
    words[i] = i == 0 ? (3u | (code << 3)) : code;
}
```

### 3. 建立直接和间接输入

查询 GDeflate 1.0 方法位。源区分配 96×4 字节，目标区分配 32×129 字节。把源地址、目标地址与两个长度写入区域结构，另给间接命令保存一份区域记录和数值为 1 的计数。 [Demo.cpp · L107–121](Demo.cpp#L107-L121)

### 4. 逐帧选择命令

先把输出填为期望序列中不可能出现的 255。EXT 直接路径通过信息结构提交区域，NV 直接路径把方法写在区域中，间接路径则传入记录和计数的设备地址、上限及步幅。 [Demo.cpp · L144–162](Demo.cpp#L144-L162)

### 5. 让结果被两种读取者看见

将解压产生的内存写入同步到片元着色器和主机。随后绘制时直接读取目标缓冲，呈现后再用主机映射地址比对实际字节。 [Demo.cpp · L163–188](Demo.cpp#L163-L188)

### 6. 将字节排成图案

按 32 列和 129 行计算线性下标。一个 32 位字内有四个字节，按商选字、按余数选通道。横向正弦位移只改变显示时的取址位置。 [Rows.frag · L21–26](../assets/shaders/148_GDeflate/Rows.frag#L21-L26)

### 7. 统计全量匹配

对每个目标字节重新计算 `Byte(i)` 并累加相等次数。即使个别错误只会造成屏幕上很小的颜色变化，完整计数仍然可以发现它们。 [Demo.cpp · L193–198](Demo.cpp#L193-L198)

```cpp
m_Matched = 0;
for (uint32 i = 0; i < bytes; ++i)
{
    m_Matched += static_cast<uint8*>(m_Dest.cpu)[i] == Byte(i);
}
m_Stats = "384 B to 4128 B / " + std::to_string(m_Matched) + " match";
```

## 动手验证

在左上角用 `Mode` 切换 `EXT direct`、`NV direct`、`EXT indirect`。

所有路径都应画出相同的色带。每帧先把目的地填为 0xff，完成后逐字节检查 4128 个数据，防止上一帧的正确输出掩盖错误。

本次 Windows 验证记录为 `384 B to 4128 B / 4128 match`。

**对照实验**　算出编号 0、1、32 的期望值为 3、30、3。每路贡献 1+128 个字节，总计 4128。本次输入缓冲为 384 字节，三种命令都应报告 4128 项一致。

**排查方法**　若开头就错，检查块头和固定位码的倒序。首行正确而后续错误时，重点检查长度与距离字段。仅间接路径失败时，确认计数缓冲写入的是记录数，步幅则按字节填写。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 148_GDeflate
.\build\examples\Release\148_GDeflate.exe
python tools/validate_examples.py --only 148 --exercise --frames 7 --capture
```

主要接口为 `EXT_memory_decompression / NV_memory_decompression`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 用光流硬件估计位移](../147_OpticalFlow/README.md) · [下一例 · 窗口与无窗口呈现能力](../149_SurfaceQuery/README.md)
