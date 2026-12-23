# 113 设备生成的计算命令序列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Generate.comp](../assets/shaders/113_GeneratedCommands/Generate.comp) · [Shade.comp](../assets/shaders/113_GeneratedCommands/Shade.comp)

第一个计算着色器把条带编号和调度尺寸写成32条带令牌的命令。驱动按布局解析推送常量和计算调度，第二段着色器处理互不重叠的区间。

![113_GeneratedCommands · Windows · NVIDIA GeForce RTX 4080 · `Bands`](../../preview/113_GeneratedCommands.png)

Windows · NVIDIA GeForce RTX 4080 · `Bands`

## 工作原理

让第一段计算程序决定后续计算要操作的条带和工作组数量。每条记录的第一个字是要写入推送常量的编号，随后三个字是调度尺寸。设备生成命令的布局负责解释这些字节。与单纯的间接调度相比，一条序列还可以在调度前更新状态。

**设备准备**　`deviceGeneratedCommands` 让驱动按令牌布局解释 GPU 写出的参数。结合 `bufferDeviceAddress`，把生产者的写入位置与执行信息中的地址逐项对齐。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L18) → [查询和启用特性](Demo.cpp#L21-L56) → [准备资源](Demo.cpp#L66-L152) → [录制命令](Demo.cpp#L154-L174)

## 实现步骤

### 1. 分离生产管线和消费管线

确认计算阶段支持设备生成命令。生产管线把命令流当作存储缓冲写入，消费管线把画布作为存储图像输出。两套布局分别描述各自的资源接口。 [Demo.cpp · L68–107](Demo.cpp#L68-L107)

### 2. 定义两种令牌

第一种令牌从记录起点取 4 字节，写到推送常量偏移 16，即 `data.x` 所在处。第二种从 `offsetof(Job,dispatch)` 读取三个工作组数量。每条序列的步幅固定为 `sizeof(Job)`。 [Demo.cpp · L110–122](Demo.cpp#L110-L122)

### 3. 查询预处理空间

用消费管线、命令布局和最多 32 条序列查询内存需求。若要求额外存储，按报告的类型与对齐分配。将命令流地址、范围和预处理空间交给执行信息。 [Demo.cpp · L131–150](Demo.cpp#L131-L150)

### 4. 生成三十二条记录

一个工作组内有 32 个调用。乘数 13 与 32 互质，取模后形成每条带恰好一次的排列。宽度先按条带数向上取整，再按消费着色器的 8×8 工作组向上取整。 [Generate.comp · L19–22](../assets/shaders/113_GeneratedCommands/Generate.comp#L19-L22)

```glsl
uint i = gl_LocalInvocationID.x;
uint stripe = (i * 13u + uint(pc.time * 8.)) % 32u;
uint w = (uint(pc.data.x) + 31) / 32;
jobs[i] = uvec4(stripe, (w + 7) / 8, (uint(pc.data.y) + 7) / 8, 1);
```

### 5. 同步并执行序列

生产者写入后，把数据开放给命令预处理、间接读取和主机检查。绑定消费管线与画布，先推送公共参数。执行命令的布尔参数为假，表示没有在此前显式完成预处理。 [Demo.cpp · L163–172](Demo.cpp#L163-L172)

```cpp
vkCmdDispatch(cmd, 1, 1, 1);
Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
    VK_PIPELINE_STAGE_2_COMMAND_PREPROCESS_BIT_EXT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
        VK_PIPELINE_STAGE_2_HOST_BIT,
    VK_ACCESS_2_COMMAND_PREPROCESS_READ_BIT_EXT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |
        VK_ACCESS_2_HOST_READ_BIT);
vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Consumer);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_DrawLayout, 0, 1, &m_DrawTable, 0, nullptr);
vkCmdPushConstants(cmd, m_DrawLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(p), &p);
MODERN_DEVICE(vkCmdExecuteGeneratedCommandsEXT)(cmd, VK_FALSE, &m_Commands);
```

### 6. 恢复编号并限制写入

`floatBitsToUint` 按位取回编号，不能用浮点数值转换代替。先拒绝超出单条带宽度的调用，再加上条带起点，最后排除超出整图的像素。两道检查分别避免相邻条带重叠和末条越界。 [Shade.comp · L16–27](../assets/shaders/113_GeneratedCommands/Shade.comp#L16-L27)

### 7. 验证没有漏掉序列

回读记录检查编号范围、非零调度尺寸以及 z 为 1。把每个条带编号对应的位设为 1，最后要求全部 32 位都置位。固定 32 条记录时，这也排除了重复编号。 [Demo.cpp · L176–189](Demo.cpp#L176-L189)

## 动手验证

在左上角用 `Mode` 切换 `Bands`、`Diamond`、`Cells`。

每条竖带来自一个生成的调度。程序读回命令流，检查所有条带编号恰好出现一次，且调度尺寸有效。

本次 Windows 验证记录为 `32 GPU-generated push + dispatch pairs`。

**对照实验**　以 1280×720 画布手算，每条带宽 40，调度尺寸应为 5×90×1。固定动画后切换三档，观察条带内部花纹变化。沿生成着色器算前两个条带编号，核对输出位置取决于编号而非数组顺序。

**排查方法**　某几列被邻居覆盖时，先看消费阶段的第一道边界判断。整列消失则优先检查令牌偏移和 `Job` 步幅，尤其要分清命令流内的源偏移与推送常量中的目标偏移。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 113_GeneratedCommands
.\build\examples\Release\113_GeneratedCommands.exe
python tools/validate_examples.py --only 113 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_device_generated_commands`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 次级命令嵌套和混合渲染](../112_NestedCommands/README.md) · [下一例 · 按设备地址复制、间接复制与调度](../114_AddressCommands/README.md)
