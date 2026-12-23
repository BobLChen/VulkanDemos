# 89 子组循环移位与簇内交换

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/89_SubgroupRotate/Main.comp)

请求设备允许的子组宽度，子组中的每个线程读取循环偏移后的源线程编号。第三种模式把每八个线程分成独立的小簇。

## 运行与观察

白线表示编号 0 的数据。改变 Amount 并比较整组和簇内移位时的回绕位置。

模式包括 `Lane ID`、`Rotate`、`Clusters of 8`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 89_SubgroupRotate
.\build\examples\Release\89_SubgroupRotate.exe
python tools/validate_examples.py --only 89 --exercise --capture
```

主要接口为 `Vulkan 1.4 / shaderSubgroupRotate`。此例使用桌面版 Vulkan SDK 构建。
