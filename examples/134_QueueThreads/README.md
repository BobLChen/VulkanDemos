# 134 多线程提交到同一队列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Lanes.frag](../assets/shaders/134_QueueThreads/Lanes.frag)

在独立逻辑设备上以内部同步标志创建队列，使用相同标志取回队列。每个 CPU 线程向同一队列提交独立的命令缓冲、事件和围栏，由驱动负责队列调用的同步。

![134_QueueThreads · Windows · NVIDIA GeForce RTX 4080 · `One producer`](../../preview/134_QueueThreads.png)

Windows · NVIDIA GeForce RTX 4080 · `One producer`

## 工作原理

多个主机线程同时提交给同一队列，需要明确谁负责保护队列调用。本例创建带内部同步标志的队列，每个线程使用独立的命令缓冲、围栏和事件。CPU 任务结束只能说明提交调用返回，等到围栏完成再查看事件，才能确认 GPU 也执行了对应命令。

**设备准备**　`internallySynchronizedQueues` 允许请求内部同步队列。沿创建和获取队列的两份信息检查标志，再看各线程如何判断自己的提交已经完成。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L18) → [查询和启用特性](Demo.cpp#L21-L48) → [准备资源](Demo.cpp#L50-L131) → [录制命令](Demo.cpp#L133-L183)

## 实现步骤

### 1. 创建独立的工作设备

复用物理设备和图形队列族，在新的逻辑设备上请求一条内部同步队列。工作设备承担并发提交实验，原设备继续绘制界面，两边通过主机上的完成计数传递结果。 [Demo.cpp · L53–68](Demo.cpp#L53-L68)

### 2. 按相同标志取队列

将创建时的标志与族编号写入查询结构，通过工作设备加载 `vkGetDeviceQueue2`。查询参数与创建信息一致，确保拿到实验使用的那条队列。 [Demo.cpp · L75–82](Demo.cpp#L75-L82)

### 3. 提前录好四份命令

先从同一个命令池分配四个命令缓冲，在主线程逐个录制。每份只设置自己的事件，另配一只独立围栏。并发阶段无需多个线程同时修改命令池。 [Demo.cpp · L85–115](Demo.cpp#L85-L115)

### 4. 启动提交任务

用 1 左移档位得到 1、2、4 个生产者，重置所需围栏与事件。每个异步任务按值捕获索引，向共享队列提交自己的命令缓冲和围栏。 [Demo.cpp · L135–148](Demo.cpp#L135-L148)

### 5. 分两次确认完成

先逐个取回异步任务的返回码，再等待本轮所有围栏。最后查询每一个 GPU 事件是否处于置位状态，计数只来自实际完成的事件。 [Demo.cpp · L150–159](Demo.cpp#L150-L159)

```cpp
for (uint32 i = 0; i < count; ++i)
{
    MODERN_CHECK(pending[i].get());
}
MODERN_CHECK(vkWaitForFences(m_Worker, count, m_Done, VK_TRUE, 2000000000ull));
m_Completed = 0;
for (uint32 i = 0; i < count; ++i)
{
    m_Completed += vkGetEventStatus(m_Worker, m_Signals[i]) == VK_EVENT_SET;
}
```

### 6. 将事件数画成轨道

主机把完成计数放入推送常量。片元着色器按行号与计数的大小关系点亮轨道，条带上的运动由时间驱动。轨道顺序没有记录线程到达顺序。 [Lanes.frag · L19–24](../assets/shaders/134_QueueThreads/Lanes.frag#L19-L24)

```glsl
vec3 tint = .56 + .44 * cos(vec3(3.6, 1.3, 0.) + .8 * lane);
float pulse = fract(q.x - pc.time * (.32 + .04 * lane));
float mask = (1. - smoothstep(.26, .28, abs(q.y - .5))) * step(.105, q.x) * step(q.x, .895);
mask *= .22 + .78 * step(.09, fract(q.x * 28.));
vec3 band = lane < pc.data.x ? tint * (.45 + .55 * pulse) : vec3(.083, .125, .18);
color = vec4(vec3(.014, .026, .058) + band * mask, 1);
```

## 动手验证

在左上角用 `Mode` 切换 `One producer`、`Two producers`、`Four producers`。

切换生产者数量。面板和亮条来自完成围栏后实际读回的 GPU 事件数量，自动测试会逐个检查。不保证同一队列上的命令会并行执行。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `One producer` | GPU events 1 / 1 |
| `Two producers` | GPU events 2 / 2 |
| `Four producers` | GPU events 4 / 4 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　切到四生产者档，逐项对照 4 个任务、4 个提交返回码、4 个围栏和 4 个置位事件。切回单生产者后只检查第一个事件，避免把之前的状态重复计入。

**排查方法**　若提交成功却没有全部点亮，分别检查围栏与事件的索引、重置时机及所属逻辑设备。内部同步仅覆盖相应队列调用，其他共享对象仍要满足各自的主机同步要求。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 134_QueueThreads
.\build\examples\Release\134_QueueThreads.exe
python tools/validate_examples.py --only 134 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_internally_synchronized_queues`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 线性颜色附件复制到深度图](../133_DepthTransfer/README.md) · [下一例 · 显存绑定、检查点和故障轮询](../135_DeviceDiagnostics/README.md)
