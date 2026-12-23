# 96 空描述符与逐管线鲁棒性

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/96_RobustDescriptors/Main.comp)

显式写入 VK_NULL_HANDLE 并开启 nullDescriptor，用管线鲁棒性结构分别指定图像和缓冲区行为。可选光照来自空资源时贡献为零。

## 运行与观察

对比有效光照和空光照，Split 左半使用真实缓冲区，右半读取空描述符。

模式包括 `Bound`、`Null`、`Split`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 96_RobustDescriptors
.\build\examples\Release\96_RobustDescriptors.exe
python tools/validate_examples.py --only 96 --exercise --capture
```

主要接口为 `pipelineRobustness / VK_KHR_robustness2`。此例使用桌面版 Vulkan SDK 构建。
