# 85 动态渲染内的局部读取

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Geometry.frag](../assets/shaders/85_LocalRead/Geometry.frag) · [Light.frag](../assets/shaders/85_LocalRead/Light.frag)

在同一个动态渲染区间内，第一次绘制写入法线附件，第二次以 subpassLoad 读取同一像素。按区域同步，两次都从位置 0 写出，由动态映射决定写到哪个附件。法线附件无需在结束时写回。

## 运行与观察

切换法线、光照和轮廓，观察第二次绘制如何使用第一次的结果。

模式包括 `Lighting`、`Normals`、`Contour`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 85_LocalRead
.\build\examples\Release\85_LocalRead.exe
python tools/validate_examples.py --only 85 --exercise --capture
```

主要接口为 `Vulkan 1.4 / dynamicRenderingLocalRead`。此例使用桌面版 Vulkan SDK 构建。
