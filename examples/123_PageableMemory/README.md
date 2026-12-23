# 123 设备分配清零与显存驻留优先级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pages.comp](../assets/shaders/123_PageableMemory/Pages.comp)

申请零初始化的本地内存，在写入前复制并检查所有256个字。对同一分配设置三档驻留优先级，并绘出随后实际写过的连续区间。

![123_PageableMemory · Windows · NVIDIA GeForce RTX 4080 · `Low priority`](../../preview/123_PageableMemory.png)

Windows · NVIDIA GeForce RTX 4080 · `Low priority`

## 工作原理

要验证分配时已经清零，必须在首次显式写入前保存一份快照。随后重复清空、填充、着色，用画面显示缓冲中的标记。驻留优先级作用于整块设备内存，彩色格子仅显示程序写入的字，不能用它们推断哪些显存页发生了迁移。

**设备准备**　`zeroInitializeDeviceMemory` 对应新分配的初始内容。`memoryPriority` 和 `pageableDeviceLocalMemory` 涉及驻留策略。判断清零结果时，先找写入标记之前保留的那份快照。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L20) → [查询和启用特性](Demo.cpp#L23-L76) → [准备资源](Demo.cpp#L80-L112) → [录制命令](Demo.cpp#L114-L140)

## 实现步骤

### 1. 分配两份存储

设备缓冲含 256 个 32 位字，申请时同时传入优先级 0.5 和零初始化标志，并允许传输读写和着色器访问。回读缓冲另行分配，用于保存初始内容。 [Demo.cpp · L82–88](Demo.cpp#L82-L88)

```cpp
VkMemoryPriorityAllocateInfoEXT hint{VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT};
hint.priority = 0.5f;
m_Data = AllocateBuffer(cells * 4,
    VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_2_TRANSFER_SRC_BIT |
        VK_BUFFER_USAGE_2_TRANSFER_DST_BIT,
    false, ~0u, VK_MEMORY_ALLOCATE_ZERO_INITIALIZE_BIT_EXT, &hint);
m_Readback = NewBuffer(m_Data.size, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
```

### 2. 设置优先级并留存快照

每帧把优先级设置为 0.1、0.5 或 0.9。仅首帧复制整块数据。屏障一面保护源数据不被过早覆盖，另一面让主机能读到复制完成的目标数据。 [Demo.cpp · L116–125](Demo.cpp#L116-L125)

### 3. 先清空再填入一段标记

两次填充之间建立写后写依赖。第二次从指定字开始写入模式值 1，用字节表示偏移和长度。完成后再把传输写入开放给计算着色器。 [Demo.cpp · L126–132](Demo.cpp#L126-L132)

```cpp
vkCmdFillBuffer(cmd, m_Data.buffer, 0, m_Data.size, 0);
Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
const uint32 n = 8u + uint32(m_Value * 16);
vkCmdFillBuffer(cmd, m_Data.buffer, 4 * ((m_Frame * 5 + m_Mode * 64) % (cells - n)), n * 4, 1);
Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
```

### 4. 将字编号还原成网格

横向 32 列、纵向 8 行。行号乘 32 加列号得到缓冲索引，读取 0 或 1 作为颜色混合系数。格间的暗线由格内坐标生成。 [Pages.comp · L24–32](../assets/shaders/123_PageableMemory/Pages.comp#L24-L32)

### 5. 检查初始状态

首帧结束后逐字扫描回读缓冲。将全零结果保留下来供之后的帧显示，检查函数只依赖该结果，因此模式切换无需再次申请内存。 [Demo.cpp · L142–159](Demo.cpp#L142-L159)

## 动手验证

在左上角用 `Mode` 切换 `Low priority`、`Balanced`、`High priority`。

上方是初始零值检查和优先级请求。色块表示本帧写入内容，无法据此判断驱动是否真的换页。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Low priority` | 256/256 zero / priority 0.100000 |
| `Balanced` | 256/256 zero / priority 0.500000 |
| `High priority` | 256/256 zero / priority 0.900000 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　设首帧模式为 0，Amount 为 0.5，则连续写入 16 个字，共 64 字节，从第 0 格亮到第 15 格。下一帧保持模式，起点应向前移动 5 格。初始全零检查仍应通过。

**排查方法**　若清零检查失去意义，确认复制在第一次填充之前。若动态亮块残留，检查两次填充之间的屏障和字节换算。仅凭颜色变化无法确认驱动实际改变了驻留位置。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 123_PageableMemory
.\build\examples\Release\123_PageableMemory.exe
python tools/validate_examples.py --only 123 --exercise --frames 7 --capture
```

主要接口为 `Zero initialize / pageable device local memory`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 可变描述符、运行时常量数组与64位索引](../122_MutableDescriptors/README.md) · [下一例 · 三维图像切片视图与通用布局](../124_VolumeViews/README.md)
