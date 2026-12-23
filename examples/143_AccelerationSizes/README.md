# 143 三角形簇与分区加速结构的内存需求

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Budget.frag](../assets/shaders/143_AccelerationSizes/Budget.frag)

调用驱动的两组构建尺寸查询接口，对比三角形簇、按 64 簇成组的底层结构和按 64 个实例分区的顶层结构。只进行构建前的容量规划，未分配图中表示的整块内存。

## 运行与观察

拖动 Amount 在 64 至 4096 项间切换。青条为结构本体，橙条为构建临时空间，两者都以本模式 4096 项的两项之和为分母。蓝条表示数量占比。

模式包括 `Triangle clusters`、`Cluster BLAS`、`Partitioned TLAS`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 143_AccelerationSizes
.\build\examples\Release\143_AccelerationSizes.exe
python tools/validate_examples.py --only 143 --exercise --capture
```

主要接口为 `NV_cluster_acceleration_structure / partitioned AS`。此例使用桌面版 Vulkan SDK 构建。
