# 130 非对齐顶点和自定义重启索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Strips.vert](../assets/shaders/130_VertexCompatibility/Strips.vert) · [Palette.frag](../assets/shaders/130_VertexCompatibility/Palette.frag)

浮点坐标从偏移 1 开始，记录长度为 13 字节。动态顶点输入允许这种非对齐格式。索引缓冲绑定后用 42 分隔三个三角形带。省略色调属性时，着色器读取由健壮性规则提供的零分量。

![130_VertexCompatibility · Windows · NVIDIA GeForce RTX 4080 · `Packed floats`](../../preview/130_VertexCompatibility.png)

Windows · NVIDIA GeForce RTX 4080 · `Packed floats`

## 工作原理

顶点读取地址取决于缓冲起点、顶点编号、步幅和属性偏移。只要格式描述与字节布局一致，两套不同的存储就能产生相同几何。这个例子还将图元重启值改为 42，用它把一条索引流切成三段，方便分别辨认位置读取、属性缺失和连接错误。

**设备准备**　`legacyVertexAttributes` 与 `vertexAttributeRobustness` 涉及顶点字节的解释，`primitiveRestartIndex` 则用于指定索引序列的分段值。先把顶点缓冲和索引缓冲分开追踪。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L21) → [查询和启用特性](Demo.cpp#L24-L78) → [准备资源](Demo.cpp#L80-L113) → [录制命令](Demo.cpp#L115-L152)

## 实现步骤

### 1. 开启输入相关特性

动态顶点输入允许录制时更换属性表。旧式顶点属性支持这里的非对齐读取，属性健壮性为缺失输入提供规定值，自定义重启索引则改变带状图元的分隔符。 [Demo.cpp · L24–78](Demo.cpp#L24-L78)

### 2. 准备两份等价数据

每个顶点由两个位置分量和一个色调值组成。对齐版直接存三个浮点数，紧凑版在每组三个数前加一字节编号，并用 `memcpy` 拷贝 12 字节，避免在 CPU 上解引用未对齐的浮点指针。 [Demo.cpp · L83–96](Demo.cpp#L83-L96)

### 3. 选择带重启的拓扑

管线使用三角形带并开启图元重启，顶点输入放入动态状态表。索引流中每四个有效顶点构成一个矩形，两处 42 阻止相邻矩形之间生成连接三角形。 [Demo.cpp · L103–109](Demo.cpp#L103-L109)

### 4. 根据当前缓冲描述地址

紧凑版位置和色调偏移分别为 1、9，步幅 13。对齐版为 0、8，步幅 12。缺省色调档仍使用紧凑缓冲，只把动态属性数量从两个降为一个。 [Demo.cpp · L133–142](Demo.cpp#L133-L142)

```cpp
const uint32 offset = m_Mode == 2 ? 0 : 1;
VkVertexInputBindingDescription2EXT stream{VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT,
    nullptr, 0, 12 + offset, VK_VERTEX_INPUT_RATE_VERTEX, 1};
VkVertexInputAttributeDescription2EXT attributes[] = {
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 0, 0, VK_FORMAT_R32G32_SFLOAT,
        offset},
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 1, 0, VK_FORMAT_R32_SFLOAT,
        8 + offset}};
vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
MODERN_DEVICE(vkCmdSetVertexInputEXT)(cmd, 1, &stream, m_Mode == 1 ? 1 : 2, attributes);
```

### 5. 在绑定索引后指定分隔符

选择与步幅一致的顶点缓冲，绑定 16 位索引，随后设置重启值 42。绘制计数 14 也包括两处分隔符，不能只传 12 个实际顶点。 [Demo.cpp · L144–149](Demo.cpp#L144-L149)

```cpp
vkCmdBindVertexBuffers(cmd, 0, 1, m_Mode == 2 ? &m_Aligned->buffer : &m_Packed->buffer, &start);
vkCmdBindIndexBuffer(cmd, m_Indices->buffer, 0, VK_INDEX_TYPE_UINT16);
MODERN_DEVICE(vkCmdSetPrimitiveRestartIndexEXT)(cmd, 42);
auto pc = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(pc), &pc);
vkCmdDrawIndexed(cmd, 14, 1, 0, 0, 0);
```

### 6. 解释缺失属性

用顶点编号最低两位生成矩形内部坐标，把读入的色调作为第三分量传给片元阶段。缺失色调时该标量为零，因此三块的位置保留，颜色和波纹相位趋于一致。 [Strips.vert · L3–10](../assets/shaders/130_VertexCompatibility/Strips.vert#L3-L10)

## 动手验证

在左上角用 `Mode` 切换 `Packed floats`、`Missing tint`、`Aligned`。

非对齐和普通布局应显示同样的三组波纹，缺少色调时三组颜色相同。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Packed floats` | 13 byte stride / offset 1 |
| `Missing tint` | No tint / R = 0 |
| `Aligned` | 12 byte stride |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　手算编号 5 的位置地址。紧凑版为 5×13+1 = 66，对齐版为 5×12 = 60。暂停后在首末两档切换，三个矩形应保持一致。若仅第三块错位，特别留意步幅累积误差。

**排查方法**　若两个矩形之间出现斜面，检查重启是否启用、命令是否在索引绑定之后执行以及值是否匹配。若位置正常但色调错乱，检查第二个属性的偏移和属性计数。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 130_VertexCompatibility
.\build\examples\Release\130_VertexCompatibility.exe
python tools/validate_examples.py --only 130 --exercise --frames 7 --capture
```

主要接口为 `Legacy vertex attributes / restart / robustness`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 自定义多重采样解析](../129_CustomResolve/README.md) · [下一例 · 丢弃矩形与反向裁剪](../131_DiscardRegions/README.md)
