# 134 多线程提交到同一队列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Lanes.frag](../assets/shaders/134_QueueThreads/Lanes.frag)

在独立逻辑设备上以内部同步标志创建队列，使用相同标志取回队列。每个 CPU 线程向同一队列提交独立的命令缓冲、事件和围栏，由驱动负责队列调用的同步。

## 运行与观察

切换生产者数量。面板和亮条来自完成围栏后实际读回的 GPU 事件数量，自动测试会逐个检查。不保证同一队列上的命令会并行执行。

模式包括 `One producer`、`Two producers`、`Four producers`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 134_QueueThreads
.\build\examples\Release\134_QueueThreads.exe
python tools/validate_examples.py --only 134 --exercise --capture
```

主要接口为 `VK_KHR_internally_synchronized_queues`。此例使用桌面版 Vulkan SDK 构建。
