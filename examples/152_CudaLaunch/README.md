# 152 从 Vulkan 调度 PTX 内核

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Values.frag](../assets/shaders/152_CudaLaunch/Values.frag)

此目标单独启用 SDK 的试行扩展声明。Vulkan 命令缓冲直接调度内嵌的 256 线程 PTX 内核。若驱动返回 CUDA ELF 缓存，第三种模式还将其导入 NVX 接口，否则继续用 PTX。缓存只在当前设备的进程内使用。

![152_CudaLaunch · Windows · NVIDIA GeForce RTX 4080 · `Ramp`](../../preview/152_CudaLaunch.png)

Windows · NVIDIA GeForce RTX 4080 · `Ramp`

## 工作原理

Vulkan 可以把设备地址作为参数交给内嵌 PTX 计算入口，再由图形管线读取同一块存储。用一个简单的模 256 整数映射，可以逐项核对调用编号、参数宽度、结果地址和导入路径。第三档还检查驱动本次返回的模块缓存能否被另一套接口接受。

**设备准备**　`bufferDeviceAddress` 让内核能够接收目标地址。再对照 `VK_NVX_binary_import` 和 `VK_NV_cuda_kernel_launch` 的模块与函数创建过程，核对传入的参数宽度。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L20) → [查询和启用特性](Demo.cpp#L23-L58) → [准备资源](Demo.cpp#L60-L147) → [录制命令](Demo.cpp#L154-L208)

## 实现步骤

### 1. 确认模块与地址能力

请求缓冲设备地址、二进制导入和 CUDA 内核调度能力。这个目标在包含头文件前单独打开试行扩展声明，编译期声明和运行时功能都要具备。 [Demo.cpp · L23–58](Demo.cpp#L23-L58)

### 2. 按线程编号写出结果

内核加载 64 位目标地址和 32 位乘数，取局部线程 x 编号 i，计算 `i × multiplier + 7` 的低八位。每项占 4 字节，因此把 i 乘以 4 后加到目标地址上。 [Demo.cpp · L71–78](Demo.cpp#L71-L78)

```cpp
ld.param.u64 %p1, [dst];
ld.param.u32 %r1, [multiplier];
mov.u32 %r2, %tid.x;
mad.lo.u32 %r3, %r2, %r1, 7;
and.b32 %r4, %r3, 255;
mul.wide.u32 %p2, %r2, 4;
add.u64 %p3, %p1, %p2;
st.global.u32 [%p3], %r4;
```

### 3. 由源码得到入口和缓存

将 PTX 数据及其大小交给模块创建接口，再按名称 `paint` 创建函数。缓存查询先取字节数，只有非零时才分配对应大小的数组取回内容。 [Demo.cpp · L82–106](Demo.cpp#L82-L106)

### 4. 有条件地导入二进制

先检查长度、ELF 文件头和机器字段，符合本例条件才用 NVX 接口创建模块和同名函数。只处理当前进程内从当前设备取得的数据。没有匹配缓存时保留 PTX 入口。 [Demo.cpp · L109–129](Demo.cpp#L109-L129)

### 5. 传递同一套调用参数

将 1024 字节输出区预填为全 1 位型。参数数组依次指向设备地址变量和乘数变量。两种命令都只启动一个含 256 个线程的块，只有第三档且导入成功时才调用 NVX。 [Demo.cpp · L149–181](Demo.cpp#L149-L181)

### 6. 将输出排成方格

写入完成后，经屏障让片元阶段和主机读取结果。画面按 16×16 排列，用行号乘 16 加列号取得一项，除以 255 后再调色。颜色还会随时间轻微移动。 [Values.frag · L21–25](../assets/shaders/152_CudaLaunch/Values.frag#L21-L25)

### 7. 逐项核验实际路径

读取全部 256 个整数，按当前乘数独立计算期望值。显示的 PTX、NVX 或回退标签取决于实际分支，最后的字节数表示这次取回的模块缓存大小。 [Demo.cpp · L212–220](Demo.cpp#L212-L220)

```cpp
for (uint32 i = 0; i < 256; ++i)
{
    if (static_cast<uint32*>(m_Output->mapped)[i] != ((i * Multiplier() + 7) & 255))
    {
        throw std::runtime_error("PTX output mismatch");
    }
}
m_Stats = (m_Mode == 2 ? (m_Imported ? "NVX" : "PTX fallback") : "PTX") + std::string(" / 256 match / ") +
          std::to_string(m_Bytes) + " B";
```

## 动手验证

在左上角用 `Mode` 切换 `Ramp`、`Permutation`、`Cache import`。

切换线性、置换和缓存模式。面板标明实际走的接口与缓存字节数，逐项核对 256 个结果。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Ramp` | PTX / 256 match / 3112 B |
| `Permutation` | PTX / 256 match / 3112 B |
| `Cache import` | NVX / 256 match / 3112 B |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　取 i = 4，三档乘数为 1、73、19，输出应为 11、43、83。乘数都是奇数，因此每档都会把 0 到 255 各输出一次。本次缓存为 3112 字节，第三档确实走到 NVX。

**排查方法**　若结果每隔四项才对，优先检查字节地址与数组下标是否混用。若第三档显示 PTX 回退，先看缓存长度与格式检查。此时数值仍可正确，但不能据此声称已执行导入路径。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 152_CudaLaunch
.\build\examples\Release\152_CudaLaunch.exe
python tools/validate_examples.py --only 152 --exercise --frames 7 --capture
```

主要接口为 `NV_cuda_kernel_launch / NVX_binary_import`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 间接计算、复制与进度标记](../151_IndirectCompute/README.md) · [下一例 · 指定驱动枚举与外部计算队列](../153_DriverInterop/README.md)
