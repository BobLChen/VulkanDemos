# 127 低延迟标记与呈现节奏

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.frag](../assets/shaders/127_LatencyMarkers/Orbit.frag)

通过交换链创建链启用低延迟模式，给每帧分配编号并写入模拟及提交标记。低延迟模式用时间线信号量等待驱动的唤醒信号，成对呈现模式每两次呈现提交一份节奏配置。

## 运行与观察

常规模式还调用旧版 vkGetSleepStatusLegacyNV 查询状态。观察驱动返回的帧记录数量和节奏反馈。表盘为动画参照，提交区间包含框架的呈现调用，帧记录可能尚未就绪。这里不测量端到端输入延迟。

模式包括 `Regular`、`Low latency`、`Meter pair`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 127_LatencyMarkers
.\build\examples\Release\127_LatencyMarkers.exe
python tools/validate_examples.py --only 127 --exercise --capture
```

主要接口为 `VK_NV_low_latency2 / NV_present_metering`。此例使用桌面版 Vulkan SDK 构建。
