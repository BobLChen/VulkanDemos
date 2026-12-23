# 121 FP8 与 BF16 精度和量化误差

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/121_Precision/Main.comp)

将同一浮点分布实际转换为 BF16、四指数位三尾数位和五指数位两尾数位的八位浮点格式，再还原为单精度用于显示。

![121_Precision · Windows · NVIDIA GeForce RTX 4080 · `BF16`](../../preview/121_Precision.png)

Windows · NVIDIA GeForce RTX 4080 · `BF16`

## 工作原理

量化把连续输入映射到一组可表示的数。把量化后的值再转成单精度，与原值相减，就能直接看到舍入方向与幅度。相同指数区间内，尾数位较少的格式通常呈现更宽的台阶。这个实验把范围限制在 0 到 1，主要比较局部间隔。

**设备准备**　将 `shaderFloat16`、`shaderFloat8` 和 `shaderBFloat16Type` 分别对应到三类数值表示。选一个输入，观察它在哪次类型转换后第一次产生误差。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L57) → [准备资源](Demo.cpp#L59-L77) → [录制命令](Demo.cpp#L79-L88)

## 实现步骤

### 1. 开启数据类型

请求半精度、八位浮点和 BF16 类型支持。三种格式共用同一条计算管线，结果最终写入普通 RGBA 图像，避免让显示目标的格式随实验变化。 [Demo.cpp · L21–57](Demo.cpp#L21-L57)

### 2. 建立参照梯度

横坐标决定线性基线，再叠加时间相关的小幅正弦并钳制。输入与纵坐标无关，因此同一列的上、中、下三段具有相同的原始值。 [Main.comp · L19–24](../assets/shaders/121_Precision/Main.comp#L19-L24)

### 3. 先缩窄再还原

分别构造三种低精度标量，再转回 `float`。还原后的单精度保留了量化损失。三种转换都写在同一处，模式只选择用于下一步的结果。 [Main.comp · L25–28](../assets/shaders/121_Precision/Main.comp#L25-L28)

```glsl
float b = float(bfloat16_t(inputValue));
float e4 = float(floate4m3_t(inputValue));
float e5 = float(floate5m2_t(inputValue));
float quantized = pc.mode == 0 ? b : (pc.mode == 1 ? e4 : e5);
```

### 4. 分离显示误差

上段绘制输入，中段绘制量化值，两者使用相同的余弦调色。下段直接用数值之差，正误差增加红色，负误差增加蓝色，绿色反映误差绝对值。 [Main.comp · L29–35](../assets/shaders/121_Precision/Main.comp#L29-L35)

```glsl
float v = uv.y < .32 ? inputValue : quantized;
vec3 rgb = .53 + .45 * cos(vec3(1., 2.4, 4.5) + v * 6.);
if (uv.y > .66)
{
    float error = (quantized - inputValue) * (8. + pc.value * 25.);
    rgb = vec3(.07, .12, .19) + vec3(max(error, 0.), abs(error) * .35, max(-error, 0.));
}
```

### 5. 选择放大倍数

误差增益为 `8 + 25 × Amount`。当底部接近饱和时降低增益，再观察每个台阶中部的符号翻转。输出只有有限的颜色范围，不能由饱和色反推精确误差。 [Main.comp · L33–38](../assets/shaders/121_Precision/Main.comp#L33-L38)

## 动手验证

在左上角用 `Mode` 切换 `BF16`、`E4M3`、`E5M2`。

从上至下是原始颜色、量化颜色和误差放大。红蓝分别指示正负误差，Amount 调节放大倍率。

**对照实验**　在 0.5 到 1 这个指数区间，E4M3 的相邻间隔为 1/16，E5M2 为 1/8。暂停后沿同一段缓慢上升的梯度数台阶，比较两档的间距与下方红蓝条带的宽度。

**排查方法**　若误差区几乎全暗，先用 E5M2 放大观察。确认差值在调色之前计算，并检查是否误把还原后的值同时当成输入和输出。此图不能用于比较大数溢出范围。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 121_Precision
.\build\examples\Release\121_Precision.exe
python tools/validate_examples.py --only 121 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_shader_float8 / VK_KHR_shader_bfloat16`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 描述符堆与按索引推送数据](../120_DescriptorHeap/README.md) · [下一例 · 可变描述符、运行时常量数组与64位索引](../122_MutableDescriptors/README.md)
