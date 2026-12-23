# 137 SPIR-V 常量数据与字节寻址

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Palette.comp.spvasm](../assets/shaders/137_ConstantData/Palette.comp.spvasm) · [Main.comp](../assets/shaders/137_ConstantData/Main.comp)

第一遍是手写 SPIR-V。OpConstantDataKHR 内嵌八个颜色值，OpRawAccessChainNV 按字节步长定位存储缓冲区，调试编译单元向前引用源文件记录。第二遍由 GLSL 消费同一缓冲区。

![137_ConstantData · Windows · NVIDIA GeForce RTX 4080 · `Stripes`](../../preview/137_ConstantData.png)

Windows · NVIDIA GeForce RTX 4080 · `Stripes`

## 工作原理

这条计算链包含两种着色器语言。汇编阶段把常量色表按字写入缓冲，GLSL 阶段只负责选索引和解包。两者通过同一份字节布局连接。先比对缓冲中的八个整数，再观察颜色，可以把寻址错误和通道顺序错误分开。

**设备准备**　从 `shaderConstantData` 对应的常量表出发，沿 `shaderRawAccessChains` 的地址计算找出写入的整数。切换到第二个模块前，先核对两个阶段约定的步幅。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L20) → [查询和启用特性](Demo.cpp#L23-L60) → [准备资源](Demo.cpp#L67-L97) → [录制命令](Demo.cpp#L99-L118)

## 实现步骤

### 1. 确定执行数量和缓冲位置

声明 8×1×1 的本地尺寸，取全局调用编号。存储缓冲位于集合 0 的绑定 1，数组步幅 4 字节。主机只调度一个工作组，正好覆盖八个元素。 [Palette.comp.spvasm · L10–19](../assets/shaders/137_ConstantData/Palette.comp.spvasm#L10-L19)

### 2. 嵌入调试记录和常量表

编译单元通过允许前向引用的扩展指令指向下一行定义的源文件信息。另定义含八个无符号整数的数组，并用 `OpConstantDataKHR` 直接写入各项的位型。 [Palette.comp.spvasm · L29–32](../assets/shaders/137_ConstantData/Palette.comp.spvasm#L29-L32)

```text
%cu = OpExtInstWithForwardRefsKHR %void %debug DebugCompilationUnit %one %four %source %two
%source = OpExtInst %void %debug DebugSource %file
%palette = OpTypeArray %uint %eight
%colors = OpConstantDataKHR %palette 0x00163252 0x00225479 0x001898a7 0x004bd6bc 0x00f2df89 0x00fc9a54 0x00dc4774 0x007347ad
```

### 3. 分别计算源和目标地址

局部表以常量数组初始化，按 x 编号用普通访问链取一个整数。目标访问链按步幅 4、索引 i、附加偏移 0 定位输出，再以 4 字节对齐写回。 [Palette.comp.spvasm · L45–51](../assets/shaders/137_ConstantData/Palette.comp.spvasm#L45-L51)

```text
%table = OpVariable %local Function %colors
%id = OpLoad %v3uint %invocation
%i = OpCompositeExtract %uint %id 0
%address = OpAccessChain %element %table %i
%rgb = OpLoad %uint %address
%output = OpRawAccessChainNV %word %buffer %four %i %zero RobustnessPerElementNV
OpStore %output %rgb Aligned 4
```

### 4. 让两条管线共享结果

绑定 0 指向输出画布，绑定 1 指向可回读的缓冲。第一遍仅生产色表，随后把写入开放给着色器和主机。第二遍调度才覆盖整张画布。 [Demo.cpp · L70–114](Demo.cpp#L70-L114)

### 5. 由图案选色

条带直接使用横坐标，方格按行错位，波浪再叠加时间扰动。取周期内的小数乘 8 得到下标。按低字节优先解包后取 `bgr`，还原常量中书写的 RGB 顺序。 [Main.comp · L24–38](../assets/shaders/137_ConstantData/Main.comp#L24-L38)

### 6. 用整数表判断正确性

CPU 保存同样的八个期望值，逐个比较缓冲字。这个检验在颜色转换之前完成，因此不会受波纹动画、亮度调制或屏幕取色误差影响。 [Demo.cpp · L120–131](Demo.cpp#L120-L131)

## 动手验证

在左上角用 `Mode` 切换 `Stripes`、`Tiles`、`Waves`。

切换条带、方砖和波纹查看颜色查找表的不同索引方式。自动测试用 CPU 逐项核对全部八个原始字。

**对照实验**　取首项 `0x00163252`，从低到高是 52、32、16、00 四个十六进制字节，重排后颜色为 RGB(22,50,82)。第 7 项的目标偏移为 28 字节，最后占用到第 31 字节。

**排查方法**　若整数比较失败，先查汇编入口尺寸和字节步幅。若整数一致但红蓝互换，检查解包后的通道选择。修改首遍时要重新汇编对应的 `.spvasm` 文件。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 137_ConstantData
.\build\examples\Release\137_ConstantData.exe
python tools/validate_examples.py --only 137 --exercise --frames 7 --capture
```

主要接口为 `ConstantDataKHR / RawAccessChainNV / forward references`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 半精度向量原子操作与计算优先级](../136_AtomicVectors/README.md) · [下一例 · 协作向量矩阵乘法](../138_CooperativeVector/README.md)
