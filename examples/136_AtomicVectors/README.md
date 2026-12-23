# 136 半精度向量原子操作与计算优先级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/136_AtomicVectors/Main.comp)

每个 8×8 工作组生成两组波纹，使用 f16vec2 共享变量做分量级原子加、最小值和最大值。计算参数从第 0 号常量存储区读取，调度之前设置计算占用优先级。

![136_AtomicVectors · Windows · NVIDIA GeForce RTX 4080 · `Add`](../../preview/136_AtomicVectors.png)

Windows · NVIDIA GeForce RTX 4080 · `Add`

## 工作原理

让 64 个调用分别计算到两个波源的信号，再把两路信号放进一个半精度向量，按分量原子更新共享值。所有调用都等到汇总结束才读取，因此同一个 8×8 块呈现统一颜色。对比最小值、平均值和最大值，可以看到块内信号的变化范围。

**设备准备**　`shaderFloat16` 提供半精度运算，`shaderFloat16VectorAtomics` 允许向量原子更新。把这两项与 `computeOccupancyPriority` 的调度提示分开，先验证计算值。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L19) → [查询和启用特性](Demo.cpp#L22-L75) → [准备资源](Demo.cpp#L77-L103) → [录制命令](Demo.cpp#L105-L126)

## 实现步骤

### 1. 查询可用的常量存储区

检查计算阶段可使用的存储区数量大于零，建立仅用于计算阶段的推送常量布局。着色器对参数块声明的存储区编号要与主机端一致。 [Demo.cpp · L77–101](Demo.cpp#L77-L101)

### 2. 分开设置调度参数与图像参数

将 Amount 写成占用优先级，将其补数用作节流参数。随后把编号 0 的存储区信息接到推送结构，再通过 `vkCmdPushConstants2` 传入当前参数。 [Demo.cpp · L108–122](Demo.cpp#L108-L122)

### 3. 一次初始化两路信号

只有局部编号 0 写入初始值。波纹范围为 0 到 1，因此取最小值时从 1 开始，另外两档从 0 开始。先同步，再从对称的两个波源各生成一个半精度分量。 [Main.comp · L25–32](../assets/shaders/136_AtomicVectors/Main.comp#L25-L32)

```glsl
if (gl_LocalInvocationIndex == 0)
{
    sum = f16vec2(pc.mode == 1 ? 1. : 0.);
}
barrier();
vec2 origin = vec2(cos(pc.time), sin(pc.time)) * .18;
vec2 wave = .5 + .5 * sin(68. * vec2(length(p - origin), length(p + origin)) + pc.time * 3.);
f16vec2 pair = f16vec2(wave);
```

### 4. 归约并等待全部贡献

各调用对共享变量执行同一种原子运算。第二次屏障确保最后一次更新也已完成。加法结果转回单精度后除以 64，另外两档直接保留极值。 [Main.comp · L33–46](../assets/shaders/136_AtomicVectors/Main.comp#L33-L46)

```glsl
if (pc.mode == 0)
{
    atomicAdd(sum, pair);
}
if (pc.mode == 1)
{
    atomicMin(sum, pair);
}
if (pc.mode == 2)
{
    atomicMax(sum, pair);
}
barrier();
vec2 v = vec2(sum) * (pc.mode == 0 ? 1. / 64. : 1.);
```

### 5. 区分两个通道

第一分量控制红色并反向影响蓝色，第二分量控制绿色。图像边界判断放在两次屏障之后，使边缘工作组也能完整参与计算。 [Main.comp · L47–50](../assets/shaders/136_AtomicVectors/Main.comp#L47-L50)

## 动手验证

在左上角用 `Mode` 切换 `Add`、`Min`、`Max`。

三个模式分别显示均值、最小值或最大值。Amount 改变调度提示，在单任务环境中不一定改变执行时间。

本次 Windows 验证记录为 `Bank 0 of 1 / priority 65%`。

**对照实验**　设某一分量在 64 个调用中有一半为 0.25，一半为 0.75，三档输出依次为 0.5、0.25、0.75。暂停比较同一块的红通道，平均值应落在两个极值之间，允许半精度舍入造成细小差异。

**排查方法**　若少数块出现异常极值，检查初始值和两次屏障。优先级百分比来自主机设置值，不能把它解释成测量到的 GPU 占用率。在同一帧重复验证 `Add` 时，半精度原子加法的累加次序可能改变，舍入误差会让 RGB 总和小幅波动。可以先对照覆盖范围，再用 `Min` 和 `Max` 检查均值的上下界。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 136_AtomicVectors
.\build\examples\Release\136_AtomicVectors.exe
python tools/validate_examples.py --only 136 --exercise --frames 7 --capture
```

主要接口为 `NV FP16 atomics / occupancy / push constant bank`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 显存绑定、检查点和故障轮询](../135_DeviceDiagnostics/README.md) · [下一例 · SPIR-V 常量数据与字节寻址](../137_ConstantData/README.md)
