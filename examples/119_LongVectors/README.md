# 119 长向量、复制构造和融合乘加

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/119_LongVectors/Main.comp)

着色器使用八分量长向量保存谐波与权重，用显式融合乘加计算相位，将一个标量复制构造成颜色偏置。

![119_LongVectors · Windows · NVIDIA GeForce RTX 4080 · `Octaves`](../../preview/119_LongVectors.png)

Windows · NVIDIA GeForce RTX 4080 · `Octaves`

## 工作原理

一个像素由八个不同阶数的正弦波叠加而成。把八个振幅和八个权重分别排成向量，逐分量相乘即可得到各阶贡献。带符号求和保留相消，平方和则衡量各分量总能量。两幅图使用相同数据，差别来自最后如何归约。

**设备准备**　在 `longVector` 支持的向量上，观察 `shaderReplicatedComposites` 怎样构造重复分量，再跟到 `shaderFmaFloat32` 对应的乘加运算。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L19) → [查询和启用特性](Demo.cpp#L22-L59) → [准备资源](Demo.cpp#L61-L79) → [录制命令](Demo.cpp#L81-L90)

## 实现步骤

### 1. 对齐设备与着色器能力

分别请求长向量、复制构造和单精度融合乘加。在 [Build](Demo.cpp#L61-L79) 中将画布绑定为存储图像，创建带有本例计算阶段的管线。向量的八个分量属于同一次调用，与 8×8 工作组的大小无关。 [Demo.cpp · L22–59](Demo.cpp#L22-L59)

### 2. 声明扩展指令

用 `spirv_instruction` 标出扩展、能力和操作码，分别暴露三个标量输入的融合乘加和从一个标量构造三通道向量的函数。后者用于生成统一的颜色偏置。 [Main.comp · L16–20](../assets/shaders/119_LongVectors/Main.comp#L16-L20)

```glsl
spirv_instruction(extensions = ["SPV_KHR_fma"], capabilities = [6030], id = 4427)
float fused(float a,
    float b, float c);
spirv_instruction(extensions = ["SPV_EXT_replicated_composites"], capabilities = [6024], id = 4463)
vec3 replicate(float value);
```

### 3. 填入八个频带

下标从 0 开始，阶数从 1 开始。将角度乘以阶数再减去时间的部分交给 `fused`，随后加入径向相位。每一阶的权重是阶数与控制值之和的倒数。 [Main.comp · L28–37](../assets/shaders/119_LongVectors/Main.comp#L28-L37)

### 4. 对比三种归约

首先逐分量相乘。默认档把八项相加，权重档按屏幕横坐标选一项并加纵向渐变，能量档把加权向量与自身点乘再放大三倍。 [Main.comp · L38–51](../assets/shaders/119_LongVectors/Main.comp#L38-L51)

```glsl
vector<float, 8> blend = amplitudes * weights;
float wave = 0.;
for (int i = 0; i < 8; ++i)
{
    wave += blend[i];
}
if (pc.mode == 1)
{
    wave = weights[clamp(int(uv.x * 8.), 0, 7)] * 7. + p.y;
}
if (pc.mode == 2)
{
    wave = dot(blend, blend) * 3.;
}
```

### 5. 统一映射到颜色

将 0.52 复制到三个分量，并对三个通道施加不同余弦相位。比较数值时要在余弦映射前看 `wave`，最终颜色对输入具有周期性。 [Main.comp · L52–55](../assets/shaders/119_LongVectors/Main.comp#L52-L55)

## 动手验证

在左上角用 `Mode` 切换 `Octaves`、`Weights`、`Energy`。

在加权叠加、各通道权重和能量图之间切换，改变 Amount 可调节高频衰减。

**对照实验**　在纸上设加权结果只有 +0.5 和 −0.5 两项非零。普通求和得到 0，能量档得到 1.5。再看权重档，从左向右固定同一高度，对照阶数如何影响权重。

**排查方法**　若权重条带少一列，检查横坐标乘 8 后的下标截取范围。编译器无法识别长向量或扩展指令时，应先看着色器编译日志，设备特性开启只能解决运行阶段的要求。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 119_LongVectors
.\build\examples\Release\119_LongVectors.exe
python tools/validate_examples.py --only 119 --exercise --frames 7 --capture
```

主要接口为 `Long vectors / replicated composites / FMA`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 分离式屏障与子组分区归约](../118_SplitBarrier/README.md) · [下一例 · 描述符堆与按索引推送数据](../120_DescriptorHeap/README.md)
