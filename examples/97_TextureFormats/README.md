# 97 低位宽纹理与 HDR 块压缩

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Palette.frag](../assets/shaders/97_TextureFormats/Palette.frag)

查询 64 位格式标志，按真实位宽编码一张渐变图。桌面第三档使用 maintenance5 的 A1B5G5R5，手机第三档上传 ASTC HDR 的 4×4 常量色块，块内颜色为半精度。

![97_TextureFormats · Windows · NVIDIA GeForce RTX 4080 · `RGBA8`](../../preview/97_TextureFormats.png)

Windows · NVIDIA GeForce RTX 4080 · `RGBA8`

<details>
<summary>查看 Android 真机截图</summary>

![97_TextureFormats · Android · Adreno 740 · RGBA8](../../preview/97_TextureFormats_Android.png)

Android · Adreno 740 · RGBA8

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 97 --exercise --frames 7 --logs build/validation/97-frame7
```

</details>

## 工作原理

一张渐变图可以采用不同的存储单位。RGBA8 每像素四字节，两个打包格式每像素两字节。手机的第三档则按 4×4 像素一块编码，每块 16 字节。只要图像格式、输入字节和拷贝范围相互匹配，片元阶段都可以通过同一条采样指令读取颜色。

**设备准备**　手机路径检查 `textureCompressionASTC_HDR`，桌面路径在 Vulkan 1.4 上启用 `maintenance5`。先确认编译的是哪条路径，再用相应格式的像素或块尺寸计算上传字节数。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L20) → [查询和启用特性](Demo.cpp#L23-L68) → [准备资源](Demo.cpp#L88-L156) → [录制命令](Demo.cpp#L158-L204)

## 实现步骤

### 1. 列出平台对应的格式

前两档固定为 RGBA8 和 A4R4G4B4。Windows 第三档使用 A1B5G5R5，Android 检查 ASTC HDR 并选择浮点 4×4 块。比较画面前应先确认面板上的格式名。 [Demo.cpp · L70–86](Demo.cpp#L70-L86)

### 2. 计算上传空间

对每个候选格式查询最优平铺的采样及传输目标能力，再创建 256×256 的图像。RGBA8 需要 256 KB，16 位格式需要 128 KB。ASTC 有 64×64 个块，恰好 64 KB。 [Demo.cpp · L92–110](Demo.cpp#L92-L110)

### 3. 构建手机常量色块

以块坐标计算颜色，先写常量色块的头部，再写四个半精度通道的位模式。每次迭代填充一个完整块，块内十六个像素共用同一颜色。该编码仅构造教学用的常量块。 [Demo.cpp · L111–126](Demo.cpp#L111-L126)

### 4. 按位打包桌面纹素

RGBA8 原样保留各通道。4444 格式对每个分量右移四位并把不透明度置满。1555 格式将颜色右移三位，蓝、绿、红分别占高、中、低五位，最高位单独留给透明度。 [Demo.cpp · L128–140](Demo.cpp#L128-L140)

```cpp
else if (i == 0)
{
    *out++ = uint16(r | g << 8);
    *out++ = uint16(b | 0xff00);
}
else if (i == 1)
{
    *out++ = uint16(0xf000 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4);
}
else
{
    *out++ = uint16(0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | r >> 3);
}
```

### 5. 一次上传三张图

首帧把目标图像转入传输布局，使用 `vkCmdCopyBufferToImage2` 上传，再切回着色器只读布局。即使源数据按块排列，拷贝范围仍描述图像的像素范围。之后只切换采样集合。 [Demo.cpp · L160–180](Demo.cpp#L160-L180)

### 6. 保持显示路径一致

用同一个轻微径向扰动生成坐标，钳制后采样。`Amount` 统一调整显示亮度。暂停后看渐变区比看高亮饱和区更容易比较色阶。 [Palette.frag · L17–20](../assets/shaders/97_TextureFormats/Palette.frag#L17-L20)

## 动手验证

在左上角用 `Mode` 切换 `RGBA8`、`RGBA4444`、`Third format`。

对比面板的字节数和色阶。手机的 HDR 色阶覆盖不同曝光，降低 Amount 可以看到高亮细节。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `RGBA8` | RGBA8 / 256 KB | RGBA8 / 256 KB |
| `RGBA4444` | A4R4G4B4 / 128 KB | A4R4G4B4 / 128 KB |
| `Third format` | A1B5G5R5 / 128 KB | ASTC HDR 4x4 / 64 KB |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　固定时间并降低亮度，先对比 RGBA8 与 RGBA4444 的渐变台阶。再看第三档的实际格式与上传容量。手机由常量色块产生的块状过渡和桌面五位颜色量化有不同原因。

**排查方法**　红蓝互换时核对打包格式名与各分量位移。压缩纹理错位时则核对遍历次数与每块写入长度。面板容量来自暂存缓冲，并不代表图像在设备上的实际分配量。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 97_TextureFormats
.\build\examples\Release\97_TextureFormats.exe
python tools/validate_examples.py --only 97 --exercise --frames 7 --capture
```

主要接口为 `Format features 2 / A4R4G4B4 / ASTC HDR`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 空描述符与逐管线鲁棒性](../96_RobustDescriptors/README.md) · [下一例 · 双平面 4:4:4 色彩转换](../98_PlanarColor/README.md)
