# 135 显存绑定、检查点和故障轮询

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Signals.frag](../assets/shaders/135_DeviceDiagnostics/Signals.frag)

独立的调试回调只统计内存地址绑定和释放次数。绘制前后插入两个检查点，呈现后以零超时查询故障计数。旧版 EXT 查询仅在已经收到设备丢失错误时才允许调用。仅检查内部句柄是否存在及着色器中止消息上限，不打印指针或原始地址。

![135_DeviceDiagnostics · Windows · NVIDIA GeForce RTX 4080 · `Memory`](../../preview/135_DeviceDiagnostics.png)

Windows · NVIDIA GeForce RTX 4080 · `Memory`

## 工作原理

调试回调、命令检查点和设备故障报告分别回答资源绑定发生了多少次、命令流在哪里插入了标记、驱动有没有报告异常。将三者分开记录，健康设备上也能观察诊断机制。画面中的波形是模式指示，真正的诊断信息来自主机查询。

**设备准备**　`reportAddressBinding` 用于接收地址绑定事件，`deviceFault` 涉及设备故障信息。示例正常运行时只观察可安全采集的记录，不主动触发设备丢失。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L27) → [查询和启用特性](Demo.cpp#L30-L83) → [准备资源](Demo.cpp#L108-L140) → [录制命令](Demo.cpp#L142-L169)

## 实现步骤

### 1. 启用各类诊断入口

请求地址绑定回调、故障报告、检查点和内部句柄能力。与着色器中止有关的特性用于查询消息容量，示例的绘制流程不会主动触发中止或设备丢失。 [Demo.cpp · L10–27](Demo.cpp#L10-L27)

### 2. 筛选地址绑定事件

遍历回调数据的扩展链，只处理地址绑定结构。按绑定类型递增两个原子计数器，既能处理来自不同线程的通知，也不需要把设备地址写进日志。 [Demo.cpp · L85–105](Demo.cpp#L85-L105)

### 3. 注册并触发可观察的分配

限定调试消息的级别和类别，注册时传入实例指针供回调更新计数。再查询内部句柄是否存在和中止消息容量，并创建一块 65536 字节的缓冲触发资源活动。 [Demo.cpp · L108–136](Demo.cpp#L108-L136)

### 4. 给绘制区间命名

把两个生命周期稳定的字符串放在绘制区间前后作为检查点标记。界面报告的是这里插入的标记数量，正常运行时没有根据故障现场恢复最后执行位置。 [Demo.cpp · L144–168](Demo.cpp#L144-L168)

```cpp
auto mark = MODERN_DEVICE(vkCmdSetCheckpointNV);
mark(cmd, "Before diagnostics");
TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
colorTarget.imageView = m_Canvas->imageView;
colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
rendering.renderArea.extent = m_Extent;
rendering.layerCount = 1;
rendering.colorAttachmentCount = 1;
rendering.pColorAttachments = &colorTarget;
vkCmdBeginRendering(cmd, &rendering);
Viewport(cmd);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
const Push params = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
vkCmdDraw(cmd, 3, 1, 0, 0);

vkCmdEndRendering(cmd);
mark(cmd, "After diagnostics");
```

### 5. 以零超时轮询

呈现后查询 KHR 故障报告数量，无新报告时允许超时返回。只有收到设备丢失状态才尝试旧版 EXT 计数查询。其余错误仍交给统一检查逻辑。 [Demo.cpp · L173–185](Demo.cpp#L173-L185)

### 6. 区分三个读数

内存档读累计绑定和释放次数，检查点档显示标记数与句柄是否存在，故障档显示报告数和消息字节上限。结果检查要求本次报告数为零。 [Demo.cpp · L186–197](Demo.cpp#L186-L197)

```cpp
if (m_Mode == 0)
{
    m_Stats = "Bind " + std::to_string(m_Binds.load()) + " / release " + std::to_string(m_Releases.load());
}
if (m_Mode == 1)
{
    m_Stats = m_HasHandle ? "2 markers / handle available" : "2 markers / no handle";
}
if (m_Mode == 2)
{
    m_Stats = "Faults " + std::to_string(count) + " / abort limit " + std::to_string(m_MessageLimit) + " B";
}
```

## 动手验证

在左上角用 `Mode` 切换 `Memory`、`Checkpoints`、`Fault poll`。

面板显示实时计数，背景波形用来标示所选项目。正常运行期望没有故障。示例不会故意中止着色器、触发设备丢失或在正常状态读取仅限丢失后的调试数据。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Memory` | Bind 2 / release 0 |
| `Checkpoints` | 2 markers / handle available |
| `Fault poll` | Faults 0 / abort limit 65536 B |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　首轮记录的绑定数为 2，释放数为 0。回调只覆盖注册后的时间窗口，资源在取样时仍可存活，因此两数之差不能直接判定泄漏。第三档的 65536 B 是容量上限，本次故障数为 0。

**排查方法**　如果绑定计数一直为零，核对消息类别、严重级别和注册时机。不要为验证旧版接口主动制造设备丢失。本次正常运行只验证了无故障轮询路径。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 135_DeviceDiagnostics
.\build\examples\Release\135_DeviceDiagnostics.exe
python tools/validate_examples.py --only 135 --exercise --frames 7 --capture
```

主要接口为 `KHR_device_fault / binding reports / checkpoints`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 多线程提交到同一队列](../134_QueueThreads/README.md) · [下一例 · 半精度向量原子操作与计算优先级](../136_AtomicVectors/README.md)
