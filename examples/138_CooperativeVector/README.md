# 138 协作向量矩阵乘法

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Weights.comp](../assets/shaders/138_CooperativeVector/Weights.comp) · [Main.comp](../assets/shaders/138_CooperativeVector/Main.comp)

查询 GPU 支持的协作向量类型，使用 FP16 行主序权重矩阵变换 16 维输入。所有线程执行相同计算，由第一个线程把结果转换成 32 位浮点数写出。

![138_CooperativeVector · Windows · NVIDIA GeForce RTX 4080 · `Identity`](../../preview/138_CooperativeVector.png)

Windows · NVIDIA GeForce RTX 4080 · `Identity`

## 工作原理

把 16 维信号当作列向量，权重矩阵的每一行就是一个输出位置的取样规则。一个 1 表示复制某个输入，三个相邻的 1 表示把邻域相加。这里所有调用都计算同一个向量，最后只让一个调用写回，因此可以把结果逐项与 CPU 比较。

## 实现步骤

### 1. 筛选向量运算类型

枚举协作向量属性，同时检查输入类型、输入解释、矩阵解释和结果类型均为半精度。仅确认设备能做普通半精度运算还不足以选择这条路径。 [Demo.cpp · L31–43](Demo.cpp#L31-L43)

### 2. 共用存储缓冲

前 256 个半精度元素是 16×16 权重，随后留出 16 个单精度结果。计算与绘图使用相同描述符集合，后者可以直接读取结果位置。 [Demo.cpp · L44–54](Demo.cpp#L44-L54)

### 3. 填入选择矩阵

单位矩阵复制输入，反对角矩阵反转顺序，三对角矩阵合并相邻值。权重用半精度 1 的位型写入。Box filter 这一档保留原始和，边界只有两个非零权重。 [Demo.cpp · L59–62](Demo.cpp#L59-L62)

```cpp
for (int i=0;i<16;++i) for (int j=0;j<16;++j) {
    bool active=mode==0 ? i==j : mode==1 ? i+j==15 : std::abs(i-j)<=1;
    data->weights[i*16+j]=active ? 0x3c00 : 0;
}
```

### 4. 执行向量乘法

按 `1 + (7j mod 16)` 生成输入。权重每行有 16 个半精度数，行步幅为 32 字节。所有调用完成行主序矩阵乘法后，局部编号 0 负责转成单精度并写回。 [Weights.comp · L11–15](../assets/shaders/138_CooperativeVector/Weights.comp#L11-L15)

```glsl
for (int j=0;j<16;j++) inputVector[j]=float16_t(1+(7*j)%16);
coopVecMatMulNV(outputVector,inputVector,gl_ComponentTypeFloat16NV,weights,0,
                gl_ComponentTypeFloat16NV,16,16,gl_CooperativeVectorMatrixLayoutRowMajorNV,false,32);
if (gl_LocalInvocationIndex==0)
    for(int i=0;i<16;++i) bins[i]=float(outputVector[i]);
```

### 5. 同步并逐项复核

先调度一个工作组，然后将结果同时开放给绘图计算与主机。CPU 遍历每行权重，只要非零就把对应的输入加进期望值，16 项必须全部匹配。 [Demo.cpp · L63–81](Demo.cpp#L63-L81)

### 6. 识别柱高比例

将横向显示区划分为 16 个槽。普通档用 18 归一化，相邻求和档用 38。跨模式比较时应先考虑比例变化，不能直接把柱长比当作数值比。 [Main.comp · L18–23](../assets/shaders/138_CooperativeVector/Main.comp#L18-L23)

## 动手验证

在左上角用 `Mode` 切换 `Identity`、`Reverse`、`Box filter`。

柱图从左到右显示输出。单位矩阵保留顺序，反对角矩阵翻转顺序，三点核求相邻元素之和。逐项与 CPU 参考值比较。

本次 Windows 验证记录为 `FP16 matrix x vector / 16 of 16 match`。

**对照实验**　输入前三项为 1、8、15，末项为 10。反转后第一项应为 10，邻域求和的前两项应为 9、24。对照结果缓冲和柱形图分别检查数值与显示比例。

**排查方法**　如果每隔一行才正确，先看权重行步幅是否误填成 16。若只在绘图时错位，检查结果区起点是否仍是 512 字节，并确认只由一个调用写出结果。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 138_CooperativeVector
.\build\examples\Release\138_CooperativeVector.exe
python tools/validate_examples.py --only 138 --exercise --frames 7 --capture
```

主要接口为 `NV_cooperative_vector / FP16`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · SPIR-V 常量数据与字节寻址](../137_ConstantData/README.md) · [下一例 · 张量块解码与协作矩阵归约](../139_TensorDecode/README.md)
