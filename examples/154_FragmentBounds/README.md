# 154 片段测试、浮点极值与帧边界

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bounds.frag](../assets/shaders/154_FragmentBounds/Bounds.frag)

使用 AMD 早晚片段测试执行模式，丢弃轮廓外的片段，在片段着色器内用浮点原子最小值和最大值记录水平覆盖范围。把帧编号附加到呈现信息，并读取 GPA 可用性能块数量。

## 运行与观察

切换圆、椭圆与菱形。每帧将读回的水平跨度与几何公式比较，面板给出归一化宽度。只读取性能块属性，不改变 GPU 时钟或启动跟踪。

模式包括 `Disc`、`Ellipse`、`Diamond`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 154_FragmentBounds
.\build\examples\Release\154_FragmentBounds.exe
python tools/validate_examples.py --only 154 --exercise --capture
```

主要接口为 `AMD fragment tests / EXT atomic float2`。此例使用桌面版 Vulkan SDK 构建。
