# 99 浮点运算约束与分支提示

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Strict.comp](../assets/shaders/99_FloatControls/Strict.comp) · [Default.comp](../assets/shaders/99_FloatControls/Default.comp)

严格版本通过 SPV_KHR_float_controls2 将 FP32 的 FPFastMathDefault 标志设为零。另一个版本沿用默认规则。两条路径都只对经过限制的迭代上界作假设，并为常见分支提供提示。

## 运行与观察

暂停后比较分形边缘。驱动可能产生相同结果，第三档按迭代次数分色，Amount 调节放大倍数。

模式包括 `Strict`、`Default`、`Iteration bands`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 99_FloatControls
.\build\examples\Release\99_FloatControls.exe
python tools/validate_examples.py --only 99 --exercise --capture
```

主要接口为 `FloatControls2 / shaderExpectAssume`。此例使用桌面版 Vulkan SDK 构建。
