# 112 次级命令嵌套和混合渲染

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Paint.frag](../assets/shaders/112_NestedCommands/Paint.frag)

允许在一次动态渲染中混用主命令缓冲内的绘制和次级执行。第二个次级命令缓冲由第一个次级执行。最后通过 maintenance10 结构化结束命令提交。

## 运行与观察

由左至右依次出现主命令、一级次级、嵌套次级产生的花纹。第三档应同时显示三组图形。

模式包括 `Inline`、`Secondary`、`Nested`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 112_NestedCommands
.\build\examples\Release\112_NestedCommands.exe
python tools/validate_examples.py --only 112 --exercise --capture
```

主要接口为 `Nested command buffers / maintenance7 + 10`。此例使用桌面版 Vulkan SDK 构建。
