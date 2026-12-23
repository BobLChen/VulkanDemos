# 118 分离式屏障与子组分区归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/118_SplitBarrier/Main.comp)

每个线程将自己的值写入共享内存并到达屏障，在等候前独立计算调色系数。等候完毕后转置8×8块，按子组内的列编号分区求均值。

![118_SplitBarrier · Windows · NVIDIA GeForce RTX 4080 · `Input`](../../preview/118_SplitBarrier.png)

Windows · NVIDIA GeForce RTX 4080 · `Input`

## 工作原理

块内转置要读取别的线程刚写入的数据。拆分屏障允许先报告写入完成，再做一段只依赖本线程的运算，最后等齐同组成员。随后按标签在子组内做两次归约，分别算总和与人数。共享内存同步和分区求和的作用范围不同。

**设备准备**　`shaderSplitBarrier` 将到达和等待分开，`shaderSubgroupPartitioned` 允许在子组中按条件分组。先圈出两次同步之间可以独立完成的工作。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L50) → [准备资源](Demo.cpp#L52-L70) → [录制命令](Demo.cpp#L72-L81)

## 实现步骤

### 1. 建立计算管线

分别检查拆分屏障和子组分区能力。在绑定 0 写入画布的存储图像描述符。着色器以 8×8 为一组，在共享内存中为每个调用预留一个标量。 [Demo.cpp · L52–70](Demo.cpp#L52-L70)

### 2. 写入后报告到达

使用工作组内的线性下标保存波纹值。执行 `controlBarrierArrive` 时，每个调用已写完自己的槽位，但此时尚不能读取其他调用的槽位。 [Main.comp · L24–27](../assets/shaders/118_SplitBarrier/Main.comp#L24-L27)

```glsl
uint i = gl_LocalInvocationIndex;
float d = sin((p.x + p.y * .37) * 240. + pc.time) * .5 + .5;
tile[i] = d;
controlBarrierArrive();
```

### 3. 把独立运算放进等待间隙

列号每两列分一组，同时根据半径计算颜色。这两项都不读取共享数组。执行 `controlBarrierWait` 后再以 `x × 8 + y` 取值，交换行与列。 [Main.comp · L29–32](../assets/shaders/118_SplitBarrier/Main.comp#L29-L32)

```glsl
uint label = (gl_LocalInvocationID.x / 2u) % 4u;
vec3 paint = .52 + .44 * cos(vec3(1., 3., 5.) + length(p) * 12.);
controlBarrierWait();
float v = tile[gl_LocalInvocationID.x * 8u + gl_LocalInvocationID.y];
```

### 4. 求真实成员均值

由标签产生子组成员掩码，分别对转置后的数值和常数 1 做分区求和。两者相除时用实际参与人数，不假定一个子组能覆盖完整的 8×8 工作组。 [Main.comp · L33–36](../assets/shaders/118_SplitBarrier/Main.comp#L33-L36)

### 5. 显示三个阶段

原始值、转置值和分区均值只改变明暗系数。调色仍用当前位置的半径，所以比较转置前后时应跟踪波纹的倾斜方向。 [Main.comp · L37–40](../assets/shaders/118_SplitBarrier/Main.comp#L37-L40)

## 动手验证

在左上角用 `Mode` 切换 `Input`、`Transpose`、`Partition mean`。

原始细线在转置时以小块改变方向。选择分区均值后检查同组列的亮度关系。

**对照实验**　选块内坐标 (2,5)，原写入槽位为 42，转置时读取槽位 21，即坐标 (5,2) 的原值。它和第 3 列拥有同一标签，但只有同一子组内的同标签调用才会一起取平均。

**排查方法**　若转置出现随机亮点，检查所有调用是否完整执行到达与等待。若仅均值偏暗，核对两个分区求和是否传入相同掩码，避免用固定的 16 当分母。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 118_SplitBarrier
.\build\examples\Release\118_SplitBarrier.exe
python tools/validate_examples.py --only 118 --exercise --frames 7 --capture
```

主要接口为 `Split barrier / partitioned subgroup`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 四线程组投票与强制控制流汇合](../117_QuadControl/README.md) · [下一例 · 长向量、复制构造和融合乘加](../119_LongVectors/README.md)
