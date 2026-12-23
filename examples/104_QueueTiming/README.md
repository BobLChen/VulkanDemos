# 104 队列优先级查询与校准时间戳

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/104_QueueTiming/Main.comp)

枚举当前图形队列族的全局优先级，保留原调度优先级。用禁止访问受保护资源的计算管线生成图案，查询两次 GPU 时间戳，并校准设备与 Windows 性能计数器时域。

## 运行与观察

调节计算负载并观察 GPU 时间。deviation 是设备与主机时钟采样的最大偏差，不能作为帧耗时。

模式包括 `Light`、`Medium`、`Heavy`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 104_QueueTiming
.\build\examples\Release\104_QueueTiming.exe
python tools/validate_examples.py --only 104 --exercise --capture
```

主要接口为 `global priority / calibrated timestamps / protected access`。此例使用桌面版 Vulkan SDK 构建。
