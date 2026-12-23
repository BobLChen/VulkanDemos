# 111 深度钳制区间、偏移单位与可见性

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Depth.frag](../assets/shaders/111_DepthRange/Depth.frag)

D32 深度附件清为 0.65。第二档把钳制上界独立设到 0.58，第三档用强制定点单位和精确偏移改变测试结果。开启 KHR 的零到一深度规则。

![111_DepthRange · Windows · NVIDIA GeForce RTX 4080 · `Viewport clamp`](../../preview/111_DepthRange.png)

Windows · NVIDIA GeForce RTX 4080 · `Viewport clamp`

<details>
<summary>查看 --predecessor 运行截图</summary>

![111_DepthRange · 早期接口 · Viewport clamp](../../preview/111_DepthRange_Predecessor.png)

早期接口 · Viewport clamp

构建本例后，在仓库根目录执行下列命令。单独指定输出目录，保留用于对照的默认路径截图。

```powershell
python tools/validate_examples.py --only 111 --predecessor --exercise --frames 7 --capture --logs build/validation/111-early
```

</details>

## 工作原理

106 号观察的是裁剪后哪些几何仍会进入光栅化。本例增加一个深度附件，再研究哪些片元能通过比较。全部模式都把深度清成 0.65，采用严格小于测试。调低钳制上界能让更多片元通过，正的深度偏移则会让边界附近的片元更容易失败。

**设备准备**　先追踪 `--predecessor` 对 `depthClampZeroOne` 所属扩展的选择，再区分 `depthClampControl` 的范围设置与 `depthBiasControl` 的偏移设置。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L26) → [查询和启用特性](Demo.cpp#L29-L89) → [准备资源](Demo.cpp#L101-L136) → [录制命令](Demo.cpp#L138-L177)

## 实现步骤

### 1. 区分三组能力

默认使用 KHR 的零到一规则，旧接口参数选择 EXT 版本。用户指定的钳制范围和深度偏移的表示方式分别由另外两个扩展控制。这里还要求支持强制归一化表示及精确偏移。 [Demo.cpp · L29–89](Demo.cpp#L29-L89)

### 2. 构建两条管线

先让深度钳制使用视口范围，再为第二条管线设置 0.15 至 0.58 的自定义范围。两条都开启深度比较、钳制和动态偏移。0.58 小于清屏深度，因此第二条管线上界内的片元更容易通过。 [Demo.cpp · L111–135](Demo.cpp#L111-L135)

```cpp
VkPipelineViewportDepthClampControlCreateInfoEXT ranges{
    VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_DEPTH_CLAMP_CONTROL_CREATE_INFO_EXT};
ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_VIEWPORT_RANGE_EXT;
pipelineState.viewport.pNext = &ranges;
pipelineState.rendering.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
pipelineState.depthStencil.depthTestEnable = VK_TRUE;
pipelineState.depthStencil.depthWriteEnable = VK_TRUE;
pipelineState.rasterization.depthClampEnable = pipelineState.rasterization.depthBiasEnable = true;

pipelineState.stages[0].module = Module("106_ClipVolumes/Ribbons.vert", VK_SHADER_STAGE_VERTEX_BIT);
pipelineState.stages[1].module = Module("111_DepthRange/Depth.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
pipelineState.pipeline.layout = m_Layout;
MODERN_CHECK(
    vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
Own(m_Pipeline);
const VkDepthClampRangeEXT range{.15f, .58f};
ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_USER_DEFINED_RANGE_EXT;
ranges.pDepthClampRange = &range;

pipelineState.stages[0].module = Module("106_ClipVolumes/Ribbons.vert", VK_SHADER_STAGE_VERTEX_BIT);
pipelineState.stages[1].module = Module("111_DepthRange/Depth.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
pipelineState.pipeline.layout = m_Layout;
MODERN_CHECK(
    vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Bounded));
Own(m_Bounded);
```

### 3. 每帧恢复同一个基准

先转换颜色图和 D32 深度图的布局。以清除方式载入两张附件，将深度清为 0.65。最终只保留颜色，后续帧重新清深度，避免上一档的测试结果干扰当前帧。 [Demo.cpp · L140–160](Demo.cpp#L140-L160)

### 4. 改变偏移参数

指定偏移量的最小表示单位按归一化定点方式计算，并要求精确偏移。只有第三档使用正的常量因子 2300000。这个值是乘以偏移单位的因子，不能直接当成归一化深度值。 [Demo.cpp · L162–173](Demo.cpp#L162-L173)

```cpp
VkDepthBiasRepresentationInfoEXT representation{VK_STRUCTURE_TYPE_DEPTH_BIAS_REPRESENTATION_INFO_EXT};
representation.depthBiasRepresentation =
    VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT;
representation.depthBiasExact = VK_TRUE;
VkDepthBiasInfoEXT offset{VK_STRUCTURE_TYPE_DEPTH_BIAS_INFO_EXT, &representation};
offset.depthBiasConstantFactor = m_Mode == 2 ? 2300000.f : 0.f;
MODERN_DEVICE(vkCmdSetDepthBias2EXT)(cmd, &offset);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Mode == 1 ? m_Bounded : m_Pipeline);
const Push params = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
vkCmdDraw(cmd, 6, 28, 0, 0);
```

### 5. 验证覆盖顺序

三档共用 106 号的斜坡顶点着色器。回读时以不同于首像素的 RGB 数量估计覆盖范围，收齐三档后要求自定义钳制大于视口钳制，视口钳制大于正偏移档。这里没有把像素数当作深度样本值。 [Demo.cpp · L91–98](Demo.cpp#L91-L98)

## 动手验证

在左上角用 `Mode` 切换 `Viewport clamp`、`Custom clamp`、`Bias`。

追加 `--predecessor` 选择旧版 `VK_EXT_depth_clamp_zero_one` 接口。

观察每一行最右侧能通过小于测试的区域。自定义钳制应保留所有色带，施加正偏移后可见区缩小。

| 模式 | Windows 首轮记录 | 早期接口首轮记录 |
| --- | --- | --- |
| `Viewport clamp` | KHR / D32 / less than 0.65 | EXT / D32 / less than 0.65 |
| `Custom clamp` | KHR / D32 / less than 0.65 | EXT / D32 / less than 0.65 |
| `Bias` | KHR / D32 / less than 0.65 | EXT / D32 / less than 0.65 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　用默认参数跑三档，记录 `changed`。本次桌面依次为 340544、544768、312992。结合 0.58 和 0.65 的关系解释第二档为何最多。再用 `--predecessor` 重跑，比较顺序是否保持。

**排查方法**　若三档覆盖接近，先看深度附件是否真的挂入渲染信息和比较操作是否为 LESS，再检查第三档以外是否把偏移恢复成零。手动调到极端条件时，默认覆盖顺序未必仍适合作为断言。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 111_DepthRange
.\build\examples\Release\111_DepthRange.exe
python tools/validate_examples.py --only 111 --exercise --frames 7 --capture
```

主要接口为 `Depth clamp range / depth bias control`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 一次提交多组绘制与实际图元计数](../110_MultiDraw/README.md) · [下一例 · 次级命令嵌套和混合渲染](../112_NestedCommands/README.md)
