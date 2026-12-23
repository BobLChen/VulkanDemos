# 87 推送描述符和维护扩展 6

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Portal.comp](../assets/shaders/87_PushDescriptors/Portal.comp)

命令缓冲直接推送输出图像和颜色参数。Windows 的 Vulkan 1.4 路径使用 maintenance6 结构化命令，Android 使用 KHR 扩展命令。

## 运行与观察

三种主题各指向一个不同的常量缓冲区，隧道颜色和径向分段同步改变。

模式包括 `Cyan`、`Vermilion`、`Lime`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 87_PushDescriptors
.\build\examples\Release\87_PushDescriptors.exe
python tools/validate_examples.py --only 87 --exercise --capture
```

主要接口为 `Push descriptors / maintenance6`。Android 版通过设备能力检查后可从目录启动。
