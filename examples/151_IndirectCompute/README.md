# 151 间接计算、复制与进度标记

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/151_IndirectCompute/Main.comp)

用设备地址间接复制工作组尺寸，再交给普通间接调度或 NV 生成命令处理。创建可间接绑定的计算管线之前分别查询管线元数据和预处理存储需求。每帧开始与结束各写一个 GPU 进度标记。

## 运行与观察

观察模式切换后图案及标记编号。测试逐帧检查两个标记是否连续，读取画面验证调度实际产生像素。

模式包括 `Direct`、`Indirect copy`、`Generated dispatch`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 151_IndirectCompute
.\build\examples\Release\151_IndirectCompute.exe
python tools/validate_examples.py --only 151 --exercise --capture
```

主要接口为 `NV_device_generated_commands_compute / AMD markers`。此例使用桌面版 Vulkan SDK 构建。
