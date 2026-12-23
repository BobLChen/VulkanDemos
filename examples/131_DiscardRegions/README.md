# 131 丢弃矩形与反向裁剪

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/131_DiscardRegions/Scene.frag)

在同一条图形管线上动态设置两个丢弃矩形。包含模式只保留并集内的片段，排除模式留下并集之外的部分。第三种模式改用每个视口独立的反向裁剪矩形。

## 运行与观察

拖动 Amount 调整两个窗口的宽度。前两种模式的着色区域互补，最后一种只裁掉中央一块。

模式包括 `Keep windows`、`Cut windows`、`Cut center`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 131_DiscardRegions
.\build\examples\Release\131_DiscardRegions.exe
python tools/validate_examples.py --only 131 --exercise --capture
```

主要接口为 `VK_EXT_discard_rectangles / NV_scissor_exclusive`。此例使用桌面版 Vulkan SDK 构建。
