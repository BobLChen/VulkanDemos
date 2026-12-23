# 126 动态呈现模式与刷新间隔查询

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Frames.frag](../assets/shaders/126_PresentModes/Frames.frag)

按指定表面和 FIFO 模式查询兼容列表，筛除当前图像数量不满足的模式，再在每次呈现时选择。支持呈现时间扩展的表面额外查询刷新耗时。

## 运行与观察

观察实际呈现模式。第二档尝试最新就绪帧，第三档优先邮箱模式。表面不支持时明确显示 FIFO fallback。

模式包括 `FIFO`、`Latest ready`、`Low queueing`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 126_PresentModes
.\build\examples\Release\126_PresentModes.exe
python tools/validate_examples.py --only 126 --exercise --capture
```

主要接口为 `Swapchain maintenance / FIFO latest ready / timing`。此例使用桌面版 Vulkan SDK 构建。
