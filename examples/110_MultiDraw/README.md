# 110 一次提交多组绘制与实际图元计数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Braid.vert](../assets/shaders/110_MultiDraw/Braid.vert) · [Braid.frag](../assets/shaders/110_MultiDraw/Braid.frag)

在一次多绘制调用中提交长度不同的顶点区间。通过第三版扩展动态状态选择面填充方式和颜色写掩码。查询池以 maintenance9 重置标志创建，实测结果与 CPU 计算的图元总数逐帧比较。

![110_MultiDraw · Windows · NVIDIA GeForce RTX 4080 · `Streams`](../../preview/110_MultiDraw.png)

Windows · NVIDIA GeForce RTX 4080 · `Streams`

## 工作原理

多绘制命令允许把许多顶点区间放进一次 API 调用，每段仍能通过绘制编号生成独立图案。本例给每排三角形分配不同长度，再用 GPU 生成图元查询核对总数。光栅化时换成线框或关闭一个颜色通道，应该会改变像素，却不应改变生成的三角形数。

**设备准备**　`multiDraw` 使一次调用可以提交多组参数。配合 `shaderDrawParameters` 识别当前绘制，再用 `primitivesGeneratedQuery` 核对生成的图元总数。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L22) → [查询和启用特性](Demo.cpp#L25-L97) → [准备资源](Demo.cpp#L99-L124) → [录制命令](Demo.cpp#L126-L168)

## 实现步骤

### 1. 创建可复用查询池

使用 maintenance9 的创建时重置标志建立一个图元生成查询位置。第一帧可以直接使用，后续复用前仍要重置。管线另外声明多边形模式和颜色写掩码为动态状态。 [Demo.cpp · L99–120](Demo.cpp#L99-L120)

### 2. 控制光栅化结果

Outline 选择线模式，其他两档填充。颜色掩码从十六进制 F 变成 E 时，最低位的红色写入关闭，绿色、蓝色和透明度保留。原有的附件底色仍可能带有红分量。 [Demo.cpp · L129–154](Demo.cpp#L129-L154)

### 3. 生成区间并围住测量范围

条目数由 8 到 32 变化。每排分别有 24、28、32、36、40 个三角形并循环。最长一排需要 120 个顶点，所以每排起点相隔 120。将所有区间交给一次 `vkCmdDrawMultiEXT`，查询只覆盖这一次绘制。 [Demo.cpp · L155–166](Demo.cpp#L155-L166)

```cpp
const uint32 draws = 8 + uint32(m_Value * 24);
std::vector<VkMultiDrawInfoEXT> intervals(draws);
m_Expected = 0;
for (uint32 i = 0; i < draws; ++i)
{
    const uint32 triangles = 24 + (i % 5) * 4;
    intervals[i] = {i * 120, triangles * 3};
    m_Expected += triangles;
}
vkCmdBeginQuery(cmd, m_Pool, 0, 0);
MODERN_DEVICE(vkCmdDrawMultiEXT)(cmd, draws, intervals.data(), 1, 0, sizeof(VkMultiDrawInfoEXT));
vkCmdEndQuery(cmd, m_Pool, 0);
```

### 4. 找出当前位置

`gl_DrawID` 指示当前排。顶点序号对 120 取余恢复排内位置，再除以 3 得到三角形序号。最后对 3 取余选角点，并用时间函数让整排起伏。 [Braid.vert · L15–22](../assets/shaders/110_MultiDraw/Braid.vert#L15-L22)

### 5. 用 CPU 求和核对 GPU 统计

呈现后取回 64 位计数。CPU 构造区间时已累计每段的三角形数量，`CheckResult` 比较两者是否相等。线框模式的着色像素减少，不能拿这个减少量替代图元计数。 [Demo.cpp · L170–179](Demo.cpp#L170-L179)

## 动手验证

在左上角用 `Mode` 切换 `Streams`、`Outline`、`Green + blue`。

观察面板中两个图元数是否相等。切换线框后数量应保持一致，第三档关闭红通道。

本次 Windows 验证记录为 `724 / 724 triangles`。

**对照实验**　把 `Amount` 设为 0，此时提交 8 排。前五排共 160 个三角形，后三排共 84 个，面板应显示 244 对 244。再固定滑块切换三档，确认数量稳定。

**排查方法**　若统计多出一倍或包含上一帧内容，检查查询的重置时机与开始、结束位置。若后几排发生错位，核对 `firstVertex` 的间隔和传给多绘制接口的结构步幅。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 110_MultiDraw
.\build\examples\Release\110_MultiDraw.exe
python tools/validate_examples.py --only 110 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_multi_draw / primitivesGeneratedQuery`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 高通图像滤波与实际图块尺寸](../109_BoxFilter/README.md) · [下一例 · 深度钳制区间、偏移单位与可见性](../111_DepthRange/README.md)
