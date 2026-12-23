# 147 用光流硬件估计位移

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Motion.frag](../assets/shaders/147_OpticalFlow/Motion.frag)

用相差 8 像素的两幅 512×288 灰度图驱动 NV 光流队列。每个 4×4 区域返回一组带 5 位小数的有符号位移，读回后统计水平分量的中位数。

## 运行与观察

比较原图、参考图和箭头覆盖图。验收要求水平位移中位数的绝对值与 8 像素相差不超过 1 像素。

模式包括 `Input`、`Reference`、`Flow`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 147_OpticalFlow
.\build\examples\Release\147_OpticalFlow.exe
python tools/validate_examples.py --only 147 --exercise --capture
```

主要接口为 `NV_optical_flow / signed 10.5 vectors`。此例使用桌面版 Vulkan SDK 构建。
