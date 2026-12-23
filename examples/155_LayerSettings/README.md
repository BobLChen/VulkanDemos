# 155 按实例配置验证层与调试消息

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pulses.frag](../assets/shaders/155_LayerSettings/Pulses.frag)

向 Khronos 验证层单独枚举它提供的实例扩展。创建第二个 Vulkan 实例并通过 pNext 请求同步验证，再注册只计数本示例信息事件的调试回调。设置只作用于新实例。

## 运行与观察

切换发送到本进程回调的事件数量，圆点数量来自实际收到的通知。此例依赖 SDK 中的 Khronos 验证层，普通设备扩展列表不会显示这个层扩展。

模式包括 `One event`、`Four events`、`Eight events`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 155_LayerSettings
.\build\examples\Release\155_LayerSettings.exe
python tools/validate_examples.py --only 155 --exercise --capture
```

主要接口为 `VK_EXT_layer_settings / debug utils`。此例使用桌面版 Vulkan SDK 构建。
