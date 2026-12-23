# 80 片元重心坐标与解析线框

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Prism.vert](../assets/shaders/80_Barycentrics/Prism.vert) · [Scene.frag](../assets/shaders/80_Barycentrics/Scene.frag)

直接读取三角形三个顶点的属性和无透视重心坐标，利用屏幕导数推算像素到边缘的距离。无需复制顶点或增加几何着色器。

## 运行与观察

在彩色玻璃、线框和重心坐标之间切换。Amount 控制像素线宽。

模式包括 `Porcelain`、`Wireframe`、`Barycentric RGB`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 80_Barycentrics
.\build\examples\Release\80_Barycentrics.exe
python tools/validate_examples.py --only 80 --exercise --capture
```

主要接口为 `VK_KHR_fragment_shader_barycentric`。此例使用桌面版 Vulkan SDK 构建。
