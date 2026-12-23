# 81 可变片元着色率

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Lens.frag](../assets/shaders/81_ShadingRate/Lens.frag)

从物理设备筛选单采样下支持的最大片元尺寸。在同一次动态渲染中改变着色率和裁剪区，两个区域使用相同像素坐标和着色器。

## 运行与观察

Compare 模式下左边逐像素着色，右边共享片元结果。放大观察细环和扇叶交界处的阶梯。

模式包括 `1x1`、`Coarse`、`Compare`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 81_ShadingRate
.\build\examples\Release\81_ShadingRate.exe
python tools/validate_examples.py --only 81 --exercise --capture
```

主要接口为 `VK_KHR_fragment_shading_rate`。Android 版通过设备能力检查后可从目录启动。
