# 102 光追命中对象与调用重排

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Reorder.rgen](../assets/shaders/102_InvocationReorder/Reorder.rgen) · [Nvidia.rgen](../assets/shaders/102_InvocationReorder/Nvidia.rgen)

把加速结构遍历与命中着色分开，按实例编号给出三位一致性提示，随后执行命中对象关联的着色器。是否执行硬件重排由驱动决定。

## 运行与观察

追加 `--predecessor` 选择旧版 `VK_NV_ray_tracing_invocation_reorder` 接口。

比较传统跟踪与重排路径。最后一档展示用于重排的四类材质，面板只报告驱动提示，不推断加速比。

模式包括 `Trace`、`Reorder`、`Material bins`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 102_InvocationReorder
.\build\examples\Release\102_InvocationReorder.exe
python tools/validate_examples.py --only 102 --exercise --capture
```

主要接口为 `VK_EXT_ray_tracing_invocation_reorder`。此例使用桌面版 Vulkan SDK 构建。
