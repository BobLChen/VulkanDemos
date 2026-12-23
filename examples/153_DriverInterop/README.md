# 153 指定驱动枚举与外部计算队列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Queues.frag](../assets/shaders/153_DriverInterop/Queues.frag)

Windows 在当前进程已持有 NVIDIA 驱动模块时，通过其公开的 ICD 入口创建只用于枚举的实例。另用一个逻辑设备预留一条外部计算队列，按查询的长度获取互操作数据，在进程内销毁。

![153_DriverInterop · Windows · NVIDIA GeForce RTX 4080 · `Driver devices`](../../preview/153_DriverInterop.png)

Windows · NVIDIA GeForce RTX 4080 · `Driver devices`

## 工作原理

指定驱动枚举决定一个独立实例能看到哪些物理设备。外部计算队列则属于另一台逻辑设备，要先在创建设备时预留名额，再创建对象并查询配套数据。两条路径分别给出设备数和队列容量，不能把一个枚举结果理解成另一条队列已经执行了任务。

**设备准备**　区分两个层级。`VK_LUNARG_direct_driver_loading` 用在单独的探测实例，`VK_NV_external_compute_queue` 用于设备队列。枚举出 GPU 后仍要核对可预留的队列数。

按执行顺序阅读　[版本与扩展](Demo.cpp#L12-L20) → [查询和启用特性](Demo.cpp#L23-L39) → [准备资源](Demo.cpp#L82-L145) → [录制命令](Demo.cpp#L147-L186)

## 实现步骤

### 1. 找到进程已经使用的驱动

Windows 分支查询已加载模块，取得驱动的实例函数入口。将该入口放入只包含一项的驱动列表并选择排他模式。找不到模块或入口就结束这个可选的枚举步骤。 [Demo.cpp · L43–60](Demo.cpp#L43-L60)

### 2. 限制探测实例的用途

将直接驱动加载扩展及列表交给新实例。对扩展缺失或驱动不兼容作单独处理。成功后只查询物理设备数量，随即销毁探测实例，主窗口继续使用原来的实例。 [Demo.cpp · L62–78](Demo.cpp#L62-L78)

### 3. 先查询再预留

读取外部队列数上限和单份互操作数据的字节数。若任一项为零就无法继续。创建信息里只预留一条队列，避免把设备公布的上限直接当成本次申请量。 [Demo.cpp · L84–95](Demo.cpp#L84-L95)

```cpp
Driver();
auto props = Properties<VkPhysicalDeviceExternalComputeQueuePropertiesNV>(
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_COMPUTE_QUEUE_PROPERTIES_NV);
m_Limit = props.maxExternalQueues;
m_Bytes = props.externalDataSize;
if (!m_Limit || !m_Bytes)
{
    throw std::runtime_error("External compute queues unavailable");
}
VkExternalComputeQueueDeviceCreateInfoNV reserve{
    VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_DEVICE_CREATE_INFO_NV};
reserve.reservedExternalQueues = 1;
```

### 4. 创建工作设备

在原物理设备上单独创建逻辑设备，沿用图形队列族并启用外部计算队列扩展。取出该设备的第 0 条普通队列，作为外部计算队列的首选队列。 [Demo.cpp · L96–115](Demo.cpp#L96-L115)

### 5. 加载入口并读取配套数据

从工作设备取得创建、销毁和查询函数，核对三者都存在。创建外部队列后按报告长度分配字节数组，取回数据。释放回调先销毁队列再销毁其所属设备。 [Demo.cpp · L116–135](Demo.cpp#L116-L135)

### 6. 区分刻度和字节

面板末档显示一条队列与数据字节数，传给着色器的第三个数却是 1。前两档分别传入驱动枚举数和外部队列上限。这里没有向另一个进程交付互操作数据。 [Demo.cpp · L149–165](Demo.cpp#L149-L165)

```cpp
if (m_Mode == 0)
{
    m_Stats =
        m_Devices ? "Direct ICD / " + std::to_string(m_Devices) + " devices" : "Direct ICD unavailable";
}
if (m_Mode == 1)
{
    m_Stats = "External queue limit " + std::to_string(m_Limit);
}
if (m_Mode == 2)
{
    m_Stats = "One queue / " + std::to_string(m_Bytes) + " B";
}
auto p = Params();
p.data[0] = float(m_Devices);
p.data[1] = float(m_Limit);
p.data[2] = 1;
```

### 7. 显示可读的环形刻度

根据档位选择对应的计数，把圆周角归一化后乘以计数产生刻度。显示刻度数限制在 64，查看更大上限时应以状态文字为准。 [Queues.frag · L17–23](../assets/shaders/153_DriverInterop/Queues.frag#L17-L23)

## 动手验证

在左上角用 `Mode` 切换 `Driver devices`、`Queue limit`、`Reserved queue`。

查看直接枚举到的设备数、外部队列数量上限和本例的预留量，环形刻度最多绘制 64 个。无可复用入口时显示不可用。本例不另行安装驱动，不向外部进程传递队列数据。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Driver devices` | Direct ICD / 1 devices |
| `Queue limit` | External queue limit 8 |
| `Reserved queue` | One queue / 40 B |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　在这台设备上，三档外环应分别对应 1、8、1。第三档的 40 B 是那条队列的配套数据大小。对照代码找出为什么最后一档不会画出 40 个刻度。

**排查方法**　若仅第一档提示不可用，先查探测实例的入口和创建结果。若初始化报告外部队列不可用，检查主物理设备的队列属性。两项验证彼此独立，均未测试跨进程计算。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 153_DriverInterop
.\build\examples\Release\153_DriverInterop.exe
python tools/validate_examples.py --only 153 --exercise --frames 7 --capture
```

主要接口为 `LUNARG_direct_driver_loading / NV_external_compute_queue`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 从 Vulkan 调度 PTX 内核](../152_CudaLaunch/README.md) · [下一例 · 片段测试、浮点极值与帧边界](../154_FragmentBounds/README.md)
