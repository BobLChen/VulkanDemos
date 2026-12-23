# 135 显存绑定、检查点和故障轮询

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Signals.frag](../assets/shaders/135_DeviceDiagnostics/Signals.frag)

独立的调试回调只统计内存地址绑定和释放次数。绘制前后插入两个检查点，呈现后以零超时查询故障计数。旧版 EXT 查询仅在已经收到设备丢失错误时才允许调用。仅检查内部句柄是否存在及着色器中止消息上限，不打印指针或原始地址。

## 运行与观察

面板显示实时计数，背景波形用来标示所选项目。正常运行期望没有故障。示例不会故意中止着色器、触发设备丢失或在正常状态读取仅限丢失后的调试数据。

模式包括 `Memory`、`Checkpoints`、`Fault poll`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 135_DeviceDiagnostics
.\build\examples\Release\135_DeviceDiagnostics.exe
python tools/validate_examples.py --only 135 --exercise --capture
```

主要接口为 `KHR_device_fault / binding reports / checkpoints`。此例使用桌面版 Vulkan SDK 构建。
