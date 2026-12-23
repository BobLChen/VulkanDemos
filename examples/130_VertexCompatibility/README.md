# 130 非对齐顶点和自定义重启索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Strips.vert](../assets/shaders/130_VertexCompatibility/Strips.vert) · [Palette.frag](../assets/shaders/130_VertexCompatibility/Palette.frag)

浮点坐标从偏移 1 开始，记录长度为 13 字节。动态顶点输入允许这种非对齐格式。索引缓冲绑定后用 42 分隔三个三角形带。省略色调属性时，着色器读取由健壮性规则提供的零分量。

## 运行与观察

非对齐和普通布局应显示同样的三组波纹，缺少色调时三组颜色相同。

模式包括 `Packed floats`、`Missing tint`、`Aligned`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 130_VertexCompatibility
.\build\examples\Release\130_VertexCompatibility.exe
python tools/validate_examples.py --only 130 --exercise --capture
```

主要接口为 `Legacy vertex attributes / restart / robustness`。此例使用桌面版 Vulkan SDK 构建。
