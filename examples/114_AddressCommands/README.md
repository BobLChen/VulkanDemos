# 114 按设备地址复制、间接复制与调度

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Columns.comp](../assets/shaders/114_AddressCommands/Columns.comp)

直接模式指定一对地址范围，间接模式从缓冲区读取64条内存复制指令，再用带长度的设备地址调度计算着色器。每一帧在主机侧比对64个元素。

![114_AddressCommands · Windows · NVIDIA GeForce RTX 4080 · `Direct`](../../preview/114_AddressCommands.png)

Windows · NVIDIA GeForce RTX 4080 · `Direct`

## 工作原理

将 64 个整数从一块缓冲搬到另一块，既可给出一整段地址范围，也可以给出一张含 64 条复制记录的表。把源地址按列重新排列后，目标的写入顺序不变，读取顺序却能改变。这里由 CPU 准备复制表，GPU 读取并执行该表。

## 实现步骤

### 1. 准备四块用途不同的缓冲

`from` 和 `to` 各容纳 64 个四字节整数。`jobs` 存放间接复制命令，`groups` 则只保存一个计算调度尺寸。目标缓冲还要作为存储缓冲绑定到计算着色器的绑定 1。 [Demo.cpp · L30–47](Demo.cpp#L30-L47)

### 2. 按帧创建源数据

普通模式将索引原样返回，重排模式使用 `(i × 11 + frame) % 64`。源数组的值也会加上帧号再取模。每条复制记录写入源地址、唯一的目标地址和长度 4，地址偏移必须按字节计算。 [Demo.cpp · L50–58](Demo.cpp#L50-L58)

```cpp
uint32 Source(uint32 i) const { return mode == 2 ? (i*11+frame)%count : i; }

void Record(VkCommandBuffer cmd) override
{
    const auto src=Address(from), dst=Address(to);
    for (uint32 i=0; i<count; ++i) {
        static_cast<uint32*>(from->mapped)[i] = (i+frame)%count;
        static_cast<VkCopyMemoryIndirectCommandKHR*>(jobs->mapped)[i] = {src+Source(i)*4, dst+i*4, 4};
    }
```

### 3. 对照两种复制接口

直接路径的源和目标各给出一个 256 字节范围，并说明绑定状态与目标的存储用途。间接路径给出 64 条记录的基址、表长与单条步幅。两种方法传输的数据总量相等。 [Demo.cpp · L59–73](Demo.cpp#L59-L73)

### 4. 让后续阶段读到新数据

同一条屏障同时覆盖直接复制和间接复制阶段，将传输写入同步到计算及主机读取。随后通过带长度的地址范围读取 `groups`，调用 `vkCmdDispatchIndirect2KHR`。 [Demo.cpp · L75–86](Demo.cpp#L75-L86)

### 5. 显示目标数组

把横向 UV 乘 64 并钳制为合法列号。目标整数控制每列的色相与曲线高度。顺序复制得到连续趋势，重排后相邻列取到相隔较远的源元素。 [Columns.comp · L18–23](../assets/shaders/114_AddressCommands/Columns.comp#L18-L23)

### 6. 逐元素核对

用 CPU 重新计算每个目标位置的源编号及该编号在当前帧应该保存的值。任一整数不同都会使结果检查失败。这样也能识别上一帧恰好留下的有效数据。 [Demo.cpp · L90–94](Demo.cpp#L90-L94)

## 动手验证

在左上角用 `Mode` 切换 `Direct`、`Indirect`、`Stripe shuffle`。

先比较前两档，再切到 Stripe shuffle 按不同地址排列重新组合色条。

本次 Windows 验证记录为 `64 addresses / 256 bytes`。

**对照实验**　假设 `frame` 为 3，目标列 2 在重排模式应读取源列 25，该源列存放 28。普通间接模式则从列 2 读到 5。试着在检查函数停住验证两种结果。暂停时间不会冻结帧编号。

**排查方法**　首条正确但后续错位时，检查间接表的步幅是否误填成 4。单次复制长度是 4 字节，而记录还包含两段设备地址。调度尺寸缓冲也不能与复制记录表混用。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 114_AddressCommands
.\build\examples\Release\114_AddressCommands.exe
python tools/validate_examples.py --only 114 --exercise --frames 7 --capture
```

主要接口为 `Device address commands / copy memory indirect`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 设备生成的计算命令序列](../113_GeneratedCommands/README.md) · [下一例 · 子组协作矩阵乘加与逐元素校验](../115_CooperativeMatrix/README.md)
