# 121 FP8 与 BF16 精度和量化误差

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/121_Precision/Main.comp)

将同一浮点分布实际转换为 BF16、四指数位三尾数位和五指数位两尾数位的八位浮点格式，再还原为单精度用于显示。

## 运行与观察

从上至下是原始颜色、量化颜色和误差放大。红蓝分别指示正负误差，Amount 调节放大倍率。

模式包括 `BF16`、`E4M3`、`E5M2`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 121_Precision
.\build\examples\Release\121_Precision.exe
python tools/validate_examples.py --only 121 --exercise --capture
```

主要接口为 `VK_EXT_shader_float8 / VK_KHR_shader_bfloat16`。此例使用桌面版 Vulkan SDK 构建。
