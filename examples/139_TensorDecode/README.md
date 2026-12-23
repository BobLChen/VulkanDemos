# 139 张量块解码与协作矩阵归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Multiply.comp](../assets/shaders/139_TensorDecode/Multiply.comp) · [Heat.comp](../assets/shaders/139_TensorDecode/Heat.comp)

在 115 号的基础上把 FP16 权重每两个打包为一个 32 位块，使用张量寻址和标量、向量解码回调加载。矩阵乘加之后还可在协作矩阵上直接按行归约，或者逐元素修改对角线。

![139_TensorDecode · Windows · NVIDIA GeForce RTX 4080 · `Decode pairs`](../../preview/139_TensorDecode.png)

Windows · NVIDIA GeForce RTX 4080 · `Decode pairs`

## 工作原理

延续 115 号的矩阵乘法，把左矩阵固定为单位矩阵，便能把乘积与右矩阵直接比较。不同点在装载和后处理。逻辑上相邻的两列共用一个 32 位存储块，载入时由回调解出半精度值。乘加后还可以直接对协作矩阵做按行求和或按坐标修改。

**设备准备**　以 [115 号](../115_CooperativeMatrix/README.md)的 `cooperativeMatrix` 为起点，沿 `cooperativeMatrixTensorAddressing`、`cooperativeMatrixBlockLoads` 和 `cooperativeMatrixDecodeVector` 追踪一个压缩块如何变成矩阵元素。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L20) → [查询和启用特性](Demo.cpp#L23-L123) → [准备资源](Demo.cpp#L131-L188) → [录制命令](Demo.cpp#L190-L221)

## 实现步骤

### 1. 请求张量操作能力

在协作矩阵之外，明确申请灵活尺寸、张量寻址、块加载、归约、逐元素操作与向量解码。构建时仍要核对 32 线程子组下的形状和输入输出类型。 [Demo.cpp · L103–122](Demo.cpp#L103-L122)

### 2. 构造可预测输入

按行写入单位矩阵 A 的 256 个半精度数。着色器将同一段数据解释成 128 个无符号整数。右矩阵 B 保持原来的半精度数组，内容是圆环和中心矩形。 [Demo.cpp · L193–202](Demo.cpp#L193-L202)

### 3. 提供两种解码入口

每个块含一个 32 位字。标量回调解包后用块内列编号挑出一个分量，向量回调一次返回两个分量。两种读取粒度必须对同一块给出一致的元素顺序。 [Multiply.comp · L18–30](../assets/shaders/139_TensorDecode/Multiply.comp#L18-L30)

```glsl
layout (buffer_reference, std430, buffer_reference_align = 4) readonly buffer Pair
{
    uint bits;
};
float16_t scalar(const in Pair block, const in uint cell[2], const in uint lane[2])
{
    return float16_t(unpackHalf2x16(block.bits)[lane[1]]);
}

f16vec2 pair(const in Pair block, const in uint cell[2], const in uint lane[2])
{
    return f16vec2(unpackHalf2x16(block.bits));
}
```

### 4. 告诉装载器如何展开块

先创建二维张量布局，再指定块高为 1、宽为 2，逻辑尺寸仍为 16×16。对 A 使用带回调的张量装载，对 B 使用普通行主序装载，最后执行乘加。 [Multiply.comp · L56–61](../assets/shaders/139_TensorDecode/Multiply.comp#L56-L61)

```glsl
tensorLayoutNV<2> tile = createTensorLayoutNV(2);
tile = setTensorLayoutBlockSizeNV(tile, 1, 2);
tile = setTensorLayoutDimensionNV(tile, 16, 16);
coopMatLoadTensorNV(A, packed, 0, tile, scalar, pair);
coopMatLoad(B, b, 0, 16, gl_CooperativeMatrixLayoutRowMajor);
C = coopMatMulAdd(A, B, C);
```

### 5. 在存储前改变结果

行归约档把同一行各列相加并把结果铺满这一行。对角线档在行列相等时把原值翻倍，零仍为零。三档最终都按行主序存到同一位置。 [Multiply.comp · L62–70](../assets/shaders/139_TensorDecode/Multiply.comp#L62-L70)

### 6. 用简化公式复核

因为 A 是单位矩阵，CPU 只需检查 B 的原值、当前行非零数或放大后的对角值。遍历全部 256 项。显示着色器还会按模式归一化，直接以回读值判定更可靠。 [Demo.cpp · L223–253](Demo.cpp#L223-L253)

## 动手验证

在左上角用 `Mode` 切换 `Decode pairs`、`Row reduction`、`Boost diagonal`。

第一种模式应还原图案，第二种按行显示总和，第三种加强对角线。每帧检查 256 个输出与 CPU 是否相同。

本次 Windows 验证记录为 `256 / 256 entries match CPU`。

**对照实验**　看第 7 行。中心矩形覆盖列 6 到 8，圆环覆盖列 1、2、12、13，共 7 个非零位置。行归约档整行都应为 7。对角线档只有该行的第 7 列从 1 变为 2。

**排查方法**　若每对相邻列互换，检查标量回调的块内下标以及两个半字的顺序。若矩阵下半部分错位，确认传给张量布局的是 16 列逻辑元素，而非 8 个打包块。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 139_TensorDecode
.\build\examples\Release\139_TensorDecode.exe
python tools/validate_examples.py --only 139 --exercise --frames 7 --capture
```

主要接口为 `NV_cooperative_matrix2 / decode vector`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 协作向量矩阵乘法](../138_CooperativeVector/README.md) · [下一例 · 快门采样与带时间的射线](../140_MotionBlur/README.md)
