# 151 间接计算、复制与进度标记

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/151_IndirectCompute/Main.comp)

用设备地址间接复制工作组尺寸，再交给普通间接调度或 NV 生成命令处理。创建可间接绑定的计算管线之前分别查询管线元数据和预处理存储需求。每帧开始与结束各写一个 GPU 进度标记。

![151_IndirectCompute · Windows · NVIDIA GeForce RTX 4080 · `Direct`](../../preview/151_IndirectCompute.png)

Windows · NVIDIA GeForce RTX 4080 · `Direct`

## 工作原理

三种调度共用同一条计算管线，差别是工作组数量从哪里来。直接命令把数字写在命令中，间接调度从缓冲读取，生成命令路径还要按令牌布局解释这段缓冲。额外的起止标记使主机能检查这一帧是否经过预期的命令区间。

**设备准备**　使用 `indirectCopy` 准备间接数据时，先看写入的三个维度。再沿 `deviceGeneratedCompute` 找出执行阶段怎样解释同一组参数，并用前后标记核对顺序。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L21) → [查询和启用特性](Demo.cpp#L24-L82) → [准备资源](Demo.cpp#L84-L151) → [录制命令](Demo.cpp#L153-L188)

## 实现步骤

### 1. 为可间接绑定的管线分配元数据

先准备计算阶段与布局，设置间接绑定标志。查询管线元数据大小、类型和对齐，用向上对齐的设备地址填写扩展结构，再真正创建管线。 [Demo.cpp · L86–108](Demo.cpp#L86-L108)

### 2. 单独查询预处理空间

布局只有一个调度令牌和一条输入流，步幅为一个 `VkDispatchIndirectCommand`。按该布局、管线和最多一条序列查询暂存需求。它与管线自身元数据的生命周期和用途不同。 [Demo.cpp · L111–133](Demo.cpp#L111-L133)

### 3. 构造间接复制的源和目的

将宽高分别向上除以 8 得到工作组数量。源缓冲保存三个维度，目标缓冲增加间接命令用途。另一条记录保存源地址、目标地址和复制长度。最后为两枚进度标记预留 8 字节。 [Demo.cpp · L135–141](Demo.cpp#L135-L141)

```cpp
VkDispatchIndirectCommand command{(m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1};
m_Source = NewBuffer(stride, address | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &command);
m_Groups =
    NewBuffer(stride, address | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
VkCopyMemoryIndirectCommandNV entry{Address(m_Source), Address(m_Groups), stride};
m_Copy = NewBuffer(sizeof(entry), address | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, &entry);
m_Markers = NewBuffer(8, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
```

### 4. 连接命令流并同步

每帧先写开始标记。两个间接档都按设备地址执行复制，生成命令档还更新管线的间接数据。屏障确保后续读取能看到刚写入的调度尺寸和元数据。 [Demo.cpp · L143–167](Demo.cpp#L143-L167)

### 5. 根据档位提交

先统一绑定计算管线、描述符和公共参数。直接档传入三个维度，间接档读取目标缓冲偏移 0，生成档按前面的布局执行且未显式预处理。末尾写第二个标记并开放给主机读取。 [Demo.cpp · L169–187](Demo.cpp#L169-L187)

### 6. 理解模式间的图案变化

三条路径都由全局调用编号推导像素位置，最终写入前检查边界。相位还显式加上档位乘 0.8，因此即使调度覆盖完全一致，图案也有可见的相位差。 [Main.comp · L16–28](../assets/shaders/151_IndirectCompute/Main.comp#L16-L28)

### 7. 核对当前帧的标记

第一个字应等于帧编号的两倍加一，第二个字再大一。两项都必须匹配才能排除上一帧残留。它们用于确认命令进度，像素覆盖仍需结合画面检查。 [Demo.cpp · L192–197](Demo.cpp#L192-L197)

```cpp
const auto* pair = static_cast<const uint32*>(m_Markers->mapped);
if (pair[0] != 2 * m_Frame + 1 || pair[1] != 2 * m_Frame + 2)
{
    throw std::runtime_error("Dispatch marker mismatch");
}
m_Stats = "GPU markers " + std::to_string(pair[0]) + " / " + std::to_string(pair[1]);
```

## 动手验证

在左上角用 `Mode` 切换 `Direct`、`Indirect copy`、`Generated dispatch`。

观察模式切换后图案及标记编号。测试逐帧检查两个标记是否连续，读取画面验证调度实际产生像素。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Direct` | GPU markers 1 / 2 |
| `Indirect copy` | GPU markers 3 / 4 |
| `Generated dispatch` | GPU markers 5 / 6 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　给定 1280×720 画布，三个维度应为 160、90、1，合计 14400 个工作组。帧编号为 2 时两个标记应为 5 和 6。把三个数字与标记分别对应到两个不同的缓冲。

**排查方法**　直接模式正常、两个间接模式同时失败时，先检查复制记录、目标缓冲用途和写后读依赖。若仅生成命令失败，再检查元数据更新、令牌步幅与预处理缓冲大小。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 151_IndirectCompute
.\build\examples\Release\151_IndirectCompute.exe
python tools/validate_examples.py --only 151 --exercise --frames 7 --capture
```

主要接口为 `NV_device_generated_commands_compute / AMD markers`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 移动片段密度图的高精度区域](../150_DensityOffset/README.md) · [下一例 · 从 Vulkan 调度 PTX 内核](../152_CudaLaunch/README.md)
