# 115 子组协作矩阵乘加与逐元素校验

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Multiply.comp](../assets/shaders/115_CooperativeMatrix/Multiply.comp) · [Heat.comp](../assets/shaders/115_CooperativeMatrix/Heat.comp)

查询支持的协作矩阵乘加形状，使用32线程子组执行16×16矩阵相乘。输入是可精确编码的半精度零和一，累加为单精度，CPU 独立检查全部256项。

![115_CooperativeMatrix · Windows · NVIDIA GeForce RTX 4080 · `Identity`](../../preview/115_CooperativeMatrix.png)

Windows · NVIDIA GeForce RTX 4080 · `Identity`

## 工作原理

一个子组共同计算矩阵块，元素在各线程中的分布由实现决定。把左矩阵 A 的一行当作选择器，就能预言输出的整行。该行只有一个 1 时复制 B 的某一行，有相邻三个 1 时把 B 的三行相加。这样既能看懂热图，也能独立判断乘法方向。

**设备准备**　`cooperativeMatrix` 允许使用协作矩阵，`cooperativeMatrixProperties2` 提供进一步的属性查询。能否使用本例的 16×16 分块，还要看驱动返回的类型和尺寸组合。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L79) → [准备资源](Demo.cpp#L87-L144) → [录制命令](Demo.cpp#L146-L177)

## 实现步骤

### 1. 先确定运算形状

指定子组作用域和大小 32，再枚举运算属性。筛选前两项为半精度、累加与结果为单精度的组合，并检查 M、N、K 的粒度均能整除 16。找不到时终止，避免按错误形状创建管线。 [Demo.cpp · L87–111](Demo.cpp#L87-L111)

### 2. 让两遍计算共用数据

绑定 0 放画布，绑定 1 放矩阵缓冲。只给乘法管线指定 32 线程子组，把工作组中的 32 个调用组织成一次协作。热图阶段可以独立按像素并行。 [Demo.cpp · L113–142](Demo.cpp#L113-L142)

### 3. 编码输入

将 1 写成半精度位型 `0x3c00`。A 的主对角线、反对角线、三对角带分别产生原图、上下翻转以及纵向三行求和。B 由圆环和中心矩形构成。 [Demo.cpp · L149–158](Demo.cpp#L149-L158)

### 4. 完成乘加

把累加器清零，按行优先、每行 16 个元素装载 A 和 B。子组共同执行 `A × B + C` 并存回结果。所有参与调用都执行这组操作。 [Multiply.comp · L19–24](../assets/shaders/115_CooperativeMatrix/Multiply.comp#L19-L24)

```glsl
coopmat<float, gl_ScopeSubgroup, 16, 16, gl_MatrixUseAccumulator> C =
    coopmat<float, gl_ScopeSubgroup, 16, 16, gl_MatrixUseAccumulator>(0.);
coopMatLoad(A, a, 0, 16, gl_CooperativeMatrixLayoutRowMajor);
coopMatLoad(B, b, 0, 16, gl_CooperativeMatrixLayoutRowMajor);
C = coopMatMulAdd(A, B, C);
coopMatStore(C, result, 0, 16, gl_CooperativeMatrixLayoutRowMajor);
```

### 5. 隔开两次调度

第一次只派发一个工作组。屏障把乘法写入同时开放给第二次着色器读取和后续主机读取。第二次调度才覆盖整张画布。 [Demo.cpp · L160–173](Demo.cpp#L160-L173)

```cpp
TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Multiply);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
const Push multiplyParams = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(multiplyParams), &multiplyParams);
vkCmdDispatch(cmd, 1, 1, 1);

Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
    VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Heat);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
```

### 6. 将结果映射为方格

两块输入占用 2×256×2 字节，因此结果从字节 1024 起。用行号乘 16 加列号索引，三行求和模式再除以 3 映射到亮度区间。 [Heat.comp · L13–33](../assets/shaders/115_CooperativeMatrix/Heat.comp#L13-L33)

### 7. 逐项复算

内层循环统计 A 当前行与 B 当前列中同时非零的位置数。输入值仅有 0 和 1，结果是可精确表示的小整数，因而能直接比较浮点结果，全部 256 项一致才通过。 [Demo.cpp · L179–202](Demo.cpp#L179-L202)

## 动手验证

在左上角用 `Mode` 切换 `Identity`、`Mirror`、`Convolution`。

从单位阵切换到上下镜像与三行卷积，观察热力图和匹配计数，所有模式都应为256。

本次 Windows 验证记录为 `256 / 256 entries match CPU`。

**对照实验**　取 B 的第 7 列，第 6、7、8 行在中心矩形内。三对角模式的第 7 行第 7 列结果应为 3，着色时变为 1。换到首行时只有两行参与，边缘不会循环取样。

**排查方法**　全图转向异常先核对行列顺序和步幅。若 256 项全对而显示错误，检查热图的字节偏移、方格索引和亮度归一化，这些步骤都在乘法之后。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 115_CooperativeMatrix
.\build\examples\Release\115_CooperativeMatrix.exe
python tools/validate_examples.py --only 115 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_cooperative_matrix / FP16 x FP16 to FP32`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 按设备地址复制、间接复制与调度](../114_AddressCommands/README.md) · [下一例 · 计算着色器的空间导数](../116_ComputeDerivatives/README.md)
