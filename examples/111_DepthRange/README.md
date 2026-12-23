# 111 深度钳制区间、偏移单位与可见性

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Depth.frag](../assets/shaders/111_DepthRange/Depth.frag)

D32 深度附件清为 0.65。第二档把钳制上界独立设到 0.58，第三档用强制定点单位和精确偏移改变测试结果。开启 KHR 的零到一深度规则。

## 运行与观察

追加 `--predecessor` 选择旧版 `VK_EXT_depth_clamp_zero_one` 接口。

观察每一行最右侧能通过小于测试的区域。自定义钳制应保留所有色带，施加正偏移后可见区缩小。

模式包括 `Viewport clamp`、`Custom clamp`、`Bias`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 111_DepthRange
.\build\examples\Release\111_DepthRange.exe
python tools/validate_examples.py --only 111 --exercise --capture
```

主要接口为 `Depth clamp range / depth bias control`。此例使用桌面版 Vulkan SDK 构建。
