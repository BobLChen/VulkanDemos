# 99 浮点运算约束与分支提示

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Strict.comp](../assets/shaders/99_FloatControls/Strict.comp) · [Default.comp](../assets/shaders/99_FloatControls/Default.comp)

严格版本通过 SPV_KHR_float_controls2 将 FP32 的 FPFastMathDefault 标志设为零。另一个版本沿用默认规则。两条路径都只对经过限制的迭代上界作假设，并为常见分支提供提示。

![99_FloatControls · Windows · NVIDIA GeForce RTX 4080 · `Strict`](../../preview/99_FloatControls.png)

Windows · NVIDIA GeForce RTX 4080 · `Strict`

## 工作原理

分形的每次迭代都以之前的结果为输入，边界附近细小的数值差异可能改变逃逸轮数。本例比较两份计算模块的浮点优化约束。另一个教学点是区分编译器可以信赖的假设与仅用于引导优化的分支预期。两份模块共用几乎相同的迭代代码。

**设备准备**　Vulkan 1.4 的 `shaderFloatControls2` 用于表达浮点运算约束，`shaderExpectAssume` 支持预期与假设。检查两份模块的执行模式，区分编译时约束和运行时输入。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L41) → [准备资源](Demo.cpp#L43-L72) → [录制命令](Demo.cpp#L74-L84)

## 实现步骤

### 1. 建立两条计算路径

请求浮点控制 2 和分支假设能力。在绑定 0 写入同一张输出图，再分别从 Strict 与 Default 模块创建管线。这样资源布局和调度规模不构成额外变量。 [Demo.cpp · L43–72](Demo.cpp#L43-L72)

### 2. 先保证假设成立

将迭代次数明确限制在 48 到 96 之间，然后才声明上界为正。`assumeEXT` 允许实现利用这个事实，不能替代钳制或输入校验。滑块同时影响迭代上限与观察范围。 [Strict.comp · L22–24](../assets/shaders/99_FloatControls/Strict.comp#L22-L24)

```glsl
int limit = clamp(48 + int(pc.value * 48.), 48, 96);
assumeEXT(limit > 0);
vec2 c = vec2(-.745, .119) + p * exp2(1.5 - 5. * pc.value);
```

### 3. 计算逃逸条件

把复数的实部与虚部分开保存，展开平方并加常量。模长平方大于 4 时退出。`expectEXT` 的第二个参数表达通常不会退出的预期，即使实际结果相反也要正常执行分支。 [Strict.comp · L27–36](../assets/shaders/99_FloatControls/Strict.comp#L27-L36)

### 4. 检查真正的浮点控制设置

编译脚本从反汇编中找到入口、32 位浮点类型和零常量的编号，再加入扩展与 `FPFastMathDefault` 执行模式并重新汇编。严格模块将对应默认快速数学标志设为零，单独调用一次普通 GLSL 编译不会复现这个处理。 [compile_shaders.py · L54–64](../../tools/compile_shaders.py#L54-L64)

```python
entry = find(r'OpEntryPoint GLCompute (%\d+) "main"')
fp = find(r'(%\d+) = OpTypeFloat 32')
unsigned = find(r'(%\d+) = OpTypeInt 32 0')
zero = find(rf'(%\d+) = OpConstant {unsigned} 0\b')
asm = asm.replace("OpCapability Shader", "OpCapability Shader\nOpCapability FloatControls2", 1)
asm = re.sub(r"^(\s*Op(?:Extension|ExtInstImport|MemoryModel)\b|\s*%\d+ = OpExtInstImport)",
             lambda m: 'OpExtension "SPV_KHR_float_controls2"\n' + m[1], asm, count=1, flags=re.M)
asm = re.sub(r"^.*OpEntryPoint .*$", lambda m: m[0] + f"\nOpExecutionModeId {entry} FPFastMathDefault {fp} {zero}",
             asm, count=1, flags=re.M)
source.write_text(asm, encoding="utf-8")
run([assemble, "--target-env", env, source, "-o", target])
```

### 5. 区分规则与显示方式

仅 Default 使用默认管线。Strict 和 Iteration bands 都用严格模块，后者只在着色阶段按迭代轮数压暗部分像素，方便观察边界分带。 [Demo.cpp · L74–84](Demo.cpp#L74-L84)

### 6. 解释最终图像

逃逸轮数决定颜色相位。达到上限仍未退出的点设为暗色，最后做边界检查后写图。彩色边缘对应迭代行为的变化，不能把颜色本身当成数值误差。 [Default.comp · L36–47](../assets/shaders/99_FloatControls/Default.comp#L36-L47)

## 动手验证

在左上角用 `Mode` 切换 `Strict`、`Default`、`Iteration bands`。

暂停后比较分形边缘。驱动可能产生相同结果，第三档按迭代次数分色，Amount 调节放大倍数。

本次 Windows 验证记录为 `FP32 / verified positive iteration limit`。

**对照实验**　执行 `python tools/compile_shaders.py --only 99`，对两份产物使用 `spirv-dis`，在严格版中定位 `FPFastMathDefault`。再冻结动画放大边界，切换两条管线。相同画面也是可能结果。

**排查方法**　若两份模块都不含执行模式，先查严格版本首行标记和编译脚本调用路径。若运行时仍用旧字节码，给验证命令添加 `--rebuilt`，并先重编公共依赖。不要从一张分形截图推断跨 GPU 位级一致。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 99_FloatControls
.\build\examples\Release\99_FloatControls.exe
python tools/validate_examples.py --only 99 --exercise --frames 7 --capture
```

主要接口为 `FloatControls2 / shaderExpectAssume`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 双平面 4:4:4 色彩转换](../98_PlanarColor/README.md) · [下一例 · 光线查询与实例级阴影](../100_RayQueries/README.md)
