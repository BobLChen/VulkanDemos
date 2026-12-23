# 104 队列优先级查询与校准时间戳

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/104_QueueTiming/Main.comp)

枚举当前图形队列族的全局优先级，保留原调度优先级。用禁止访问受保护资源的计算管线生成图案，查询两次 GPU 时间戳，并校准设备与 Windows 性能计数器时域。

![104_QueueTiming · Windows · NVIDIA GeForce RTX 4080 · `Light`](../../preview/104_QueueTiming.png)

Windows · NVIDIA GeForce RTX 4080 · `Light`

## 工作原理

一个计时问题有两种尺度。测量一次计算调度需要在同一 GPU 时钟域取两个时间戳。把 GPU 事件和 Windows 主机事件放到同一时间线上，则要额外校准时钟域。面板同时展示两种信息，前者是一个工作区间，后者是校准采样的不确定度。

**设备准备**　从 `VK_KHR_calibrated_timestamps` 查找能配对的时钟域。做差之前先标明哪些值是 GPU 时间戳，哪些值来自主机计时器。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L18) → [查询和启用特性](Demo.cpp#L21-L42) → [准备资源](Demo.cpp#L44-L118) → [录制命令](Demo.cpp#L120-L134)

## 实现步骤

### 1. 检查实际队列族

取得当前图形队列的族编号，在对应的队列族属性上查询全局优先级。记录时间戳的有效位数，若为零则无法在这条队列测量。列出支持的优先级不会修改当前调度级别。 [Demo.cpp · L54–85](Demo.cpp#L54-L85)

### 2. 准备时钟与查询池

确认存在 Windows 的 QPC 时钟域。读取每个设备计数对应多少纳秒的 `timestampPeriod`，为起止值申请两个查询位置。计算管线还设置了禁止访问受保护资源的标志。 [Demo.cpp · L88–116](Demo.cpp#L88-L116)

### 3. 把计算夹在两个时间戳之间

重置两个槽位，在管线开始阶段记录第一项，执行计算后在结束阶段记录第二项。画面合成与呈现位于测量范围之外。这个区间仍可能受到设备上其他活动的影响。 [Demo.cpp · L122–133](Demo.cpp#L122-L133)

```cpp
TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
auto stamp = MODERN_DEVICE(vkCmdWriteTimestamp2);
vkCmdResetQueryPool(cmd, m_Pool, 0, 2);
stamp(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, m_Pool, 0);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
const Push params = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);

stamp(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, m_Pool, 1);
```

### 4. 改变算术负载

迭代数是 `4 << pc.mode`，三档依次执行 4、8、16 轮坐标扰动和余弦累加。所有档位都保留相同的调度范围，所以可以观察增加每像素计算量的影响。 [Main.comp · L20–28](../assets/shaders/104_QueueTiming/Main.comp#L20-L28)

### 5. 换算时间并校准

读取两个 64 位结果后先作差，再只保留该队列支持的有效位，处理计数器回绕。乘以周期得到纳秒，再除以 1000 得到微秒。另一次校准调用同时采样设备和 QPC，返回最大偏差。 [Demo.cpp · L139–148](Demo.cpp#L139-L148)

```cpp
MODERN_CHECK(vkGetQueryPoolResults(m_Device, m_Pool, 0, 2, sizeof(ticks), ticks, sizeof(uint64_t),
    VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
m_Span = (ticks[1] - ticks[0]) & (UINT64_MAX >> (64 - m_Bits));
const VkCalibratedTimestampInfoKHR clock[2] = {
    {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, nullptr, VK_TIME_DOMAIN_DEVICE_KHR},
    {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, nullptr,
        VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR}};
MODERN_CHECK(MODERN_DEVICE(vkGetCalibratedTimestampsKHR)(m_Device, 2, clock, ticks, &m_Deviation));
m_Stats = "GPU " + std::to_string(uint64_t(m_Span * m_Period / 1000.)) + " us / deviation " +
          std::to_string(m_Deviation) + " ns";
```

## 动手验证

在左上角用 `Mode` 切换 `Light`、`Medium`、`Heavy`。

调节计算负载并观察 GPU 时间。deviation 是设备与主机时钟采样的最大偏差，不能作为帧耗时。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Light` | GPU 10 us / deviation 1344 ns |
| `Medium` | GPU 14 us / deviation 1344 ns |
| `Heavy` | GPU 23 us / deviation 1344 ns |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　让三个档位各运行一段时间，记录多帧的 GPU 微秒值。若某次计数差为 50000、周期为 2 纳秒，区间即为 100 微秒。再看 deviation 所用的纳秒单位，不要把它加进这次调度的时间。

**排查方法**　计时为零时检查有效位数、查询槽位复用和时间戳顺序。读数跳动时先区分 GPU 排队、负载波动与时钟校准偏差。`CheckResult` 仅检查优先级数量和计时间隔有效，不要求各档耗时成倍增加。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 104_QueueTiming
.\build\examples\Release\104_QueueTiming.exe
python tools/validate_examples.py --only 104 --exercise --frames 7 --capture
```

主要接口为 `global priority / calibrated timestamps / protected access`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 纹素缓冲区对齐和非语义调试信息](../103_TexelAlignment/README.md) · [下一例 · Vulkan 版本差异与实时能力地图](../105_FeatureAtlas/README.md)
