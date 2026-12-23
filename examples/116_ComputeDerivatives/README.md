# 116 计算着色器的空间导数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/116_ComputeDerivatives/Main.comp)

指定四线程组的二维排列，让计算着色器直接计算屏幕邻域导数。由导数估计每个像素覆盖的纹理频率。

## 运行与观察

调高 Amount 后比较原始高频环与抗锯齿结果，Gradient 用颜色编码横纵方向的偏导。

模式包括 `Raw`、`Gradient`、`Antialiased`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 116_ComputeDerivatives
.\build\examples\Release\116_ComputeDerivatives.exe
python tools/validate_examples.py --only 116 --exercise --capture
```

主要接口为 `VK_KHR_compute_shader_derivatives`。此例使用桌面版 Vulkan SDK 构建。
