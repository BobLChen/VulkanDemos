# 103 纹素缓冲区对齐和非语义调试信息

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Curve.frag](../assets/shaders/103_TexelAlignment/Curve.frag)

按 Vulkan 1.3 纹素缓冲区属性决定调色板起始偏移，并真正用非零偏移建立视图。片元着色器保留 SPV_KHR_non_semantic_info 调试记录，便于图形调试器关联源码位置。

![103_TexelAlignment · Windows · NVIDIA GeForce RTX 4080 · `Lookup`](../../preview/103_TexelAlignment.png)

Windows · NVIDIA GeForce RTX 4080 · `Lookup`

<details>
<summary>查看 Android 真机截图</summary>

![103_TexelAlignment · Android · Adreno 740 · Lookup](../../preview/103_TexelAlignment_Android.png)

Android · Adreno 740 · Lookup

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 103 --exercise --frames 7 --logs build/validation/103-frame7
```

</details>

## 工作原理

纹素缓冲把一段线性内存按指定颜色格式解释成可用整数下标读取的元素。这里刻意把调色板放在非零字节偏移处，验证缓冲视图是否从正确位置开始。着色器还保留源码调试记录，便于从一次查表操作反查到具体 GLSL 行。

**设备准备**　这里要读取的是 Vulkan 1.3 的对齐属性。用 `uniformTexelBufferOffsetSingleTexelAlignment` 决定能否按单个纹素对齐，再由字节偏移追到缓冲视图。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L35) → [准备资源](Demo.cpp#L37-L85) → [录制命令](Demo.cpp#L87-L112)

## 实现步骤

### 1. 确定合法起点

RGBA8 的一个纹素是 4 字节。如果设备允许按单个纹素对齐，选择 4。否则取 4 与设备报告的字节对齐值中的较大者。最后为前缀和有效调色板一起分配空间。 [Demo.cpp · L39–44](Demo.cpp#L39-L44)

```cpp
const auto p =
    Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
const VkDeviceSize offset = p.uniformTexelBufferOffsetSingleTexelAlignment
                                ? 4
                                : std::max<VkDeviceSize>(4, p.uniformTexelBufferOffsetAlignmentBytes);
std::vector<uint8> bytes(offset + 1024);
```

### 2. 填表并创建视图

第 `i` 个颜色从 `offset + 4i` 开始写入。红逐渐增加、蓝逐渐减少，绿色在中间较强。缓冲视图选择 RGBA8 归一化格式，指定非零起点和 1024 字节范围，因此视图内只有 256 个有效元素。 [Demo.cpp · L45–60](Demo.cpp#L45-L60)

### 3. 用视图更新描述符

创建 UNIFORM_TEXEL_BUFFER 类型的绑定。更新集合时填写的是 `pTexelBufferView`，从而保留格式和起点。着色器不需要再知道整个缓冲的前缀有多长。 [Demo.cpp · L66–80](Demo.cpp#L66-L80)

### 4. 将标量场变成调色板下标

两组距离函数构造 0 到 1 的场，乘 255 并转成整数后调用 `texelFetch`。Contour 先把输入分档，Scanlines 则在查表后按屏幕行号调整亮度。 [Curve.frag · L18–30](../assets/shaders/103_TexelAlignment/Curve.frag#L18-L30)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
float field = .5 + .5 * cos(length(p + vec2(.27, 0)) * 15. +
                            cos(length(p - vec2(.27, 0)) * 23.) * pc.value * 4. - pc.time);
if (pc.mode == 2)
{
    field = floor(field * 10.) / 10.;
}
vec4 c = texelFetch(palette, int(255. * field));
if (pc.mode == 1)
{
    c.rgb *= .35 + .65 * step(.46, fract(gl_FragCoord.y * .25));
}
color = c;
```

### 5. 保留源码关联

编译脚本识别着色器首行的非语义调试标记，开启调试记录并清理本地暂存路径。SPIR-V 仍能描述源文件与行号，调色板采样行为不依赖这些记录。 [compile_shaders.py · L111–122](../../tools/compile_shaders.py#L111-L122)

## 动手验证

在左上角用 `Mode` 切换 `Lookup`、`Scanlines`、`Contour`。

查看面板中驱动允许的偏移值，切换连续调色与分段等高线。用 spirv-dis 可查看 NonSemantic.Shader.DebugInfo.100 导入记录。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Lookup` | 4 byte offset / 256 texels | 64 byte offset / 256 texels |
| `Scanlines` | 4 byte offset / 256 texels | 64 byte offset / 256 texels |
| `Contour` | 4 byte offset / 256 texels | 64 byte offset / 256 texels |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　读取面板上的实际偏移。若为 4 字节，视图编号 0 对应底层字节 4，编号 255 对应字节 1024。切到 Contour 观察分段，再对 `Curve.frag.spv` 使用 `spirv-dis`，搜索 `NonSemantic.Shader.DebugInfo`。

**排查方法**　整幅图颜色错开一项时，先检查填表和创建视图是否用了同一偏移。`texelFetch` 使用相对纹素编号，不能再加一次字节偏移。缺少调试记录时应使用项目的编译脚本重建。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 103_TexelAlignment
.\build\examples\Release\103_TexelAlignment.exe
python tools/validate_examples.py --only 103 --exercise --frames 7 --capture
```

主要接口为 `texelBufferAlignment / non-semantic debug info`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 光追命中对象与调用重排](../102_InvocationReorder/README.md) · [下一例 · 队列优先级查询与校准时间戳](../104_QueueTiming/README.md)
