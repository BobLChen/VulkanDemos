# 153 指定驱动枚举与外部计算队列

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Queues.frag](../assets/shaders/153_DriverInterop/Queues.frag)

Windows 在当前进程已持有 NVIDIA 驱动模块时，通过其公开的 ICD 入口创建只用于枚举的实例。另用一个逻辑设备预留一条外部计算队列，按查询的长度获取互操作数据，在进程内销毁。

## 运行与观察

查看直接枚举到的设备数、外部队列数量上限和本例的预留量，环形刻度最多绘制 64 个。无可复用入口时显示不可用。本例不另行安装驱动，不向外部进程传递队列数据。

模式包括 `Driver devices`、`Queue limit`、`Reserved queue`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 153_DriverInterop
.\build\examples\Release\153_DriverInterop.exe
python tools/validate_examples.py --only 153 --exercise --capture
```

主要接口为 `LUNARG_direct_driver_loading / NV_external_compute_queue`。此例使用桌面版 Vulkan SDK 构建。
