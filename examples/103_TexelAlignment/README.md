# 103 纹素缓冲区对齐和非语义调试信息

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Curve.frag](../assets/shaders/103_TexelAlignment/Curve.frag)

按 Vulkan 1.3 纹素缓冲区属性决定调色板起始偏移，并真正用非零偏移建立视图。片元着色器保留 SPV_KHR_non_semantic_info 调试记录，便于图形调试器关联源码位置。

## 运行与观察

查看面板中驱动允许的偏移值，切换连续调色与分段等高线。用 spirv-dis 可查看 NonSemantic.Shader.DebugInfo.100 导入记录。

模式包括 `Lookup`、`Scanlines`、`Contour`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 103_TexelAlignment
.\build\examples\Release\103_TexelAlignment.exe
python tools/validate_examples.py --only 103 --exercise --capture
```

主要接口为 `texelBufferAlignment / non-semantic debug info`。Android 版通过设备能力检查后可从目录启动。
