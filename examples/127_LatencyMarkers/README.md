# 127 低延迟标记与呈现节奏

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.frag](../assets/shaders/127_LatencyMarkers/Orbit.frag)

通过交换链创建链启用低延迟模式，给每帧分配编号并写入模拟及提交标记。低延迟模式用时间线信号量等待驱动的唤醒信号，成对呈现模式每两次呈现提交一份节奏配置。

![127_LatencyMarkers · Windows · NVIDIA GeForce RTX 4080 · `Regular`](../../preview/127_LatencyMarkers.png)

Windows · NVIDIA GeForce RTX 4080 · `Regular`

## 工作原理

一次延迟测量需要把不同阶段的事件归到同一帧。程序用递增编号关联驱动唤醒、模拟标记、绘制提交和最终呈现。低延迟模式影响 CPU 开始下一段工作的时机，成对呈现影响提交节奏。能否量化延迟，还取决于驱动是否返回带时间戳的记录。

**设备准备**　从 `presentId` 找到各阶段共用的帧号。再对照 `timelineSemaphore` 与 `presentMetering`，分清 CPU 何时可以继续和呈现节奏怎样设置。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L27) → [查询和启用特性](Demo.cpp#L30-L74) → [准备资源](Demo.cpp#L84-L108) → [录制命令](Demo.cpp#L110-L165)

## 实现步骤

### 1. 启用交换链功能

申请时间线信号量、呈现编号、低延迟和节奏配置功能。将低延迟创建信息接到现有交换链创建链上，保证后续操作使用同一条交换链。 [Demo.cpp · L10–27](Demo.cpp#L10-L27)

### 2. 准备共同的帧编号

标记函数同时填写编号和阶段。创建时间线信号量，将呈现编号指针指向 `m_Serial`，并设定每批两个呈现。这样等待值和时间报告可以按同一编号追踪。 [Demo.cpp · L76–104](Demo.cpp#L76-L104)

### 3. 等待驱动唤醒

递增编号，只在档位变化时设置低延迟开关。低延迟档把时间线信号量与目标值交给驱动，再在主机端等待该值。等待成功后才进入模拟标记区间。 [Demo.cpp · L112–131](Demo.cpp#L112-L131)

### 4. 只在批次开头附加配置

每帧先清空编号结构的后继指针。到了新批次才挂上节奏配置，再把下一次允许配置的编号向前移动两帧。连续停留在第三档才能清楚观察这个规律。 [Demo.cpp · L132–139](Demo.cpp#L132-L139)

```cpp
Mark(VK_LATENCY_MARKER_SIMULATION_START_NV);
m_Id.pNext = nullptr;
if (m_Mode == 2 && m_Serial >= m_NextBatch)
{
    m_Batch.presentConfigFeedback = 0;
    m_Id.pNext = &m_Batch;
    m_NextBatch = m_Serial + m_Batch.numFramesPerBatch;
}
```

### 5. 标出模拟与提交边界

挂好呈现信息后结束模拟标记，录制图形命令。提交开始标记在录制末尾，结束标记放在呈现后的回调。理解这些位置有助于解释标记实际包围了哪些代码。 [Demo.cpp · L140–169](Demo.cpp#L140-L169)

### 6. 按数量取回报告

先向驱动查询条目数，按返回值构造报告数组。非空时再执行第二次查询。界面显示帧编号和条数，普通档额外读取旧版睡眠状态。 [Demo.cpp · L171–180](Demo.cpp#L171-L180)

```cpp
auto timings = MODERN_DEVICE(vkGetLatencyTimingsNV);
timings(m_Device, m_Swap, &info);
std::vector<VkLatencyTimingsFrameReportNV> records(info.timingCount,
    {VK_STRUCTURE_TYPE_LATENCY_TIMINGS_FRAME_REPORT_NV});
if (!records.empty())
{
    info.pTimings = records.data();
    timings(m_Device, m_Swap, &info);
}
m_Stats = "Frame " + std::to_string(m_Serial) + " / reports " + std::to_string(info.timingCount);
```

## 动手验证

在左上角用 `Mode` 切换 `Regular`、`Low latency`、`Meter pair`。

常规模式还调用旧版 vkGetSleepStatusLegacyNV 查询状态。观察驱动返回的帧记录数量和节奏反馈。表盘为动画参照，提交区间包含框架的呈现调用，帧记录可能尚未就绪。这里不测量端到端输入延迟。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Regular` | Frame 1 / reports 0 / legacy off |
| `Low latency` | Frame 2 / reports 0 |
| `Meter pair` | Frame 3 / reports 0 / status 0 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　连续保持 Meter pair，假设第一次附加配置时编号为 7，则下一批从 9 开始，8 应只有编号。对比本次日志，三档首轮均为 `reports 0`，没有足够数据计算延迟收益。

**排查方法**　中央柱条由着色器中的正弦函数生成。检查延迟要看驱动报告，条数为零时不能把柱高换算成毫秒。若唤醒超时，核对驱动收到的信号量、目标编号与主机等待值。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 127_LatencyMarkers
.\build\examples\Release\127_LatencyMarkers.exe
python tools/validate_examples.py --only 127 --exercise --frames 7 --capture
```

主要接口为 `VK_NV_low_latency2 / NV_present_metering`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 动态呈现模式与刷新间隔查询](../126_PresentModes/README.md) · [下一例 · 在同一颜色附件上读写](../128_AttachmentFeedback/README.md)
