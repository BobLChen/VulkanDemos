# 136 半精度向量原子操作与计算优先级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/136_AtomicVectors/Main.comp)

每个 8×8 工作组生成两组波纹，使用 f16vec2 共享变量做分量级原子加、最小值和最大值。计算参数从第 0 号常量存储区读取，调度之前设置计算占用优先级。

## 运行与观察

三个模式分别显示均值、最小值或最大值。Amount 改变调度提示，在单任务环境中不一定改变执行时间。

模式包括 `Add`、`Min`、`Max`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 136_AtomicVectors
.\build\examples\Release\136_AtomicVectors.exe
python tools/validate_examples.py --only 136 --exercise --capture
```

主要接口为 `NV FP16 atomics / occupancy / push constant bank`。此例使用桌面版 Vulkan SDK 构建。
