# 84 图形管线库分段编译与链接

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spectrum.frag](../assets/shaders/84_PipelineLibraries/Spectrum.frag)

分别编译顶点输入、预光栅化、片元着色器和片元输出四个库，再把四者链接为可执行管线。分段实现位于公共 Resources.cpp 的 Graphics 函数。

## 运行与观察

暂停动画后比较 Linked 与 Monolithic，两条编译路径的画面应该完全一致。第三档强调等高线。

模式包括 `Linked`、`Monolithic`、`Isolines`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 84_PipelineLibraries
.\build\examples\Release\84_PipelineLibraries.exe
python tools/validate_examples.py --only 84 --exercise --capture
```

主要接口为 `VK_EXT_graphics_pipeline_library`。此例使用桌面版 Vulkan SDK 构建。
