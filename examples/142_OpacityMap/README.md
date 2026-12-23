# 142 二态透明度微映射

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Facet.rchit](../assets/shaders/142_OpacityMap/Facet.rchit)

按第三级细分把每个三角形划分为 64 个微三角形。用 1 位表示每个区域的不透明度，把掩码构建为独立的微映射加速结构，并在构建底层三角形结构时引用它。

## 运行与观察

追加 `--predecessor` 选择旧版 `VK_EXT_opacity_micromap` 接口。

观察晶体的镂空。切换表面编号和线框模式确认能透过正面看到背面或背景。默认使用 KHR 构建接口。

模式包括 `Cutout`、`Surface ID`、`Wireframe`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 142_OpacityMap
.\build\examples\Release\142_OpacityMap.exe
python tools/validate_examples.py --only 142 --exercise --capture
```

主要接口为 `VK_KHR_opacity_micromap`。此例使用桌面版 Vulkan SDK 构建。
