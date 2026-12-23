# 133 线性颜色附件复制到深度图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Height.frag](../assets/shaders/133_DepthTransfer/Height.frag) · [Inspect.frag](../assets/shaders/133_DepthTransfer/Inspect.frag)

先检查 R32_SFLOAT 是否可作线性颜色附件，动态渲染生成高度场。随后把颜色分量原样复制到匹配的 D32_SFLOAT 深度分量，最后从深度视图采样。

## 运行与观察

面板给出真实行间距。切换深度着色、等高线和梯度，确认颜色与深度跨分量复制后的数值保持连续。

模式包括 `Depth`、`Contours`、`Slope`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 133_DepthTransfer
.\build\examples\Release\133_DepthTransfer.exe
python tools/validate_examples.py --only 133 --exercise --capture
```

主要接口为 `KHR_maintenance8 / NV_linear_color_attachment`。此例使用桌面版 Vulkan SDK 构建。
