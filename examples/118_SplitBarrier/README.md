# 118 分离式屏障与子组分区归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/118_SplitBarrier/Main.comp)

每个线程将自己的值写入共享内存并到达屏障，在等候前独立计算调色系数。等候完毕后转置8×8块，按子组内的列编号分区求均值。

## 运行与观察

原始细线在转置时以小块改变方向。选择分区均值后检查同组列的亮度关系。

模式包括 `Input`、`Transpose`、`Partition mean`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 118_SplitBarrier
.\build\examples\Release\118_SplitBarrier.exe
python tools/validate_examples.py --only 118 --exercise --capture
```

主要接口为 `Split barrier / partitioned subgroup`。此例使用桌面版 Vulkan SDK 构建。
