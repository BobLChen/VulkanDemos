# 113 设备生成的计算命令序列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Generate.comp](../assets/shaders/113_GeneratedCommands/Generate.comp) · [Shade.comp](../assets/shaders/113_GeneratedCommands/Shade.comp)

第一个计算着色器把条带编号和调度尺寸写成32条带令牌的命令。驱动按布局解析推送常量和计算调度，第二段着色器处理互不重叠的区间。

## 运行与观察

每条竖带来自一个生成的调度。程序读回命令流，检查所有条带编号恰好出现一次，且调度尺寸有效。

模式包括 `Bands`、`Diamond`、`Cells`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 113_GeneratedCommands
.\build\examples\Release\113_GeneratedCommands.exe
python tools/validate_examples.py --only 113 --exercise --capture
```

主要接口为 `VK_EXT_device_generated_commands`。此例使用桌面版 Vulkan SDK 构建。
