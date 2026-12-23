# 89 子组循环移位与簇内交换

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/89_SubgroupRotate/Main.comp)

请求设备允许的子组宽度，子组中的每个线程读取循环偏移后的源线程编号。第三种模式把每八个线程分成独立的小簇。

![89_SubgroupRotate · Windows · NVIDIA GeForce RTX 4080 · `Lane ID`](../../preview/89_SubgroupRotate.png)

Windows · NVIDIA GeForce RTX 4080 · `Lane ID`

## 工作原理

子组中的调用可以直接读取同组另一条通道提供的值。这里每条通道提供自己的编号，读取结果便能指出数据来自哪里。全组循环移位在整个子组边界回绕，分簇版本则在连续的 8 条通道内回绕。最容易观察差别的是簇边界附近的通道。

**设备准备**　先用 `shaderSubgroupRotate` 找到全组回绕的来源，再看 `shaderSubgroupRotateClustered` 为什么把回绕范围缩小到一簇。子组大小控制和完整子组决定了本例的通道排布。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L54) → [准备资源](Demo.cpp#L56-L88) → [录制命令](Demo.cpp#L90-L99)

## 实现步骤

### 1. 检查两种旋转能力

普通旋转和分簇旋转有独立功能位。同时请求子组大小控制能力，使后续选择的宽度与着色器的分簇规则匹配。 [Demo.cpp · L20–54](Demo.cpp#L20-L54)

### 2. 选定执行宽度

获取最小子组宽度，检查计算阶段能否指定宽度，并要求其落在 8 到 64 之间。将 `requiredSubgroupSize` 接到计算着色阶段的创建信息。这里的 64 是工作组宽度，未必等于子组宽度。 [Demo.cpp · L66–84](Demo.cpp#L66-L84)

### 3. 沿水平方向分派

每个工作组覆盖 64 个横向调用。宽度向上取整后分派，高度直接作为第二维组数。图像边界判断留到写回前，保证参与旋转的调用先执行同一组操作。 [Demo.cpp · L90–99](Demo.cpp#L90-L99)

### 4. 计算来源通道

将滑块映射到 1 到 16 的偏移量。以通道 7、偏移 1 为例，当子组大于 8 时，整组旋转会取通道 8，而分簇旋转回到通道 0。第一档保留原始编号作为基准。 [Main.comp · L22–26](../assets/shaders/89_SubgroupRotate/Main.comp#L22-L26)

```glsl
uint distanceLanes = 1u + uint(pc.value * 15.);
uint lane = gl_SubgroupInvocationID;
uint rotated = subgroupRotate(lane, distanceLanes);
uint clustered = subgroupClusteredRotate(lane, distanceLanes, 8);
uint selected = pc.mode == 0 ? lane : (pc.mode == 1 ? rotated : clustered);
```

### 5. 把编号转成可见条纹

用选中编号除以实际子组大小得到颜色相位。读取结果等于 0 时专门标为白色，便于追踪回绕位置。最终只把范围内的调用写到画布。 [Main.comp · L27–36](../assets/shaders/89_SubgroupRotate/Main.comp#L27-L36)

## 动手验证

在左上角用 `Mode` 切换 `Lane ID`、`Rotate`、`Clusters of 8`。

白线表示编号 0 的数据。改变 Amount 并比较整组和簇内移位时的回绕位置。

本次 Windows 验证记录为 `Required subgroup size 32`。

**对照实验**　将 `Amount` 调到 0，偏移就是 1。暂停后先观察白线，再切换两种旋转。若设备子组恰好为 8，两种结果可以一致。再把偏移设成 8，分簇旋转应回到各自原始编号。

**排查方法**　若预想的条纹周期不对，先读面板的实际子组大小，再核对 `local_size_x`。工作组内有多个子组时，通道号会在每个子组内重新从零开始。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 89_SubgroupRotate
.\build\examples\Release\89_SubgroupRotate.exe
python tools/validate_examples.py --only 89 --exercise --frames 7 --capture
```

主要接口为 `Vulkan 1.4 / shaderSubgroupRotate`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 内联常量块与模板更新](../88_InlineUniform/README.md) · [下一例 · 整数点积与四通道打包运算](../90_IntegerDot/README.md)
