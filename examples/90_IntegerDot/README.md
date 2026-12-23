# 90 整数点积与四通道打包运算

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/90_IntegerDot/Main.comp)

把 RGB 与亮度系数打包成 4×8 位整数，使用 SPIR-V 的 OpUDot 累加通道乘积。面板单独标记设备是否报告硬件加速。

## 运行与观察

观察彩色、灰度和热力图。热力图阈值受 Amount 控制。

模式包括 `Source`、`Luma`、`Heat map`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 90_IntegerDot
.\build\examples\Release\90_IntegerDot.exe
python tools/validate_examples.py --only 90 --exercise --capture
```

主要接口为 `shaderIntegerDotProduct / OpUDot`。Android 版通过设备能力检查后可从目录启动。
