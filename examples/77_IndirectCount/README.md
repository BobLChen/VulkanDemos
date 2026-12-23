# 77 GPU 剔除与间接绘制计数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.glsl](../assets/shaders/77_IndirectCount/Orbit.glsl) · [Cull.comp](../assets/shaders/77_IndirectCount/Cull.comp) · [Flock.vert](../assets/shaders/77_IndirectCount/Flock.vert) · [Flock.frag](../assets/shaders/77_IndirectCount/Flock.frag)

计算阶段并行测试 4096 个轨道实例，原子压紧 VkDrawIndirectCommand 数组。前四字节是 GPU 写出的绘制数量，图形阶段直接消费，绘制前无需 CPU 回读。

## 运行与观察

在圆形、扇形和扫掠裁剪间切换。左上角显示上一帧实际绘制数量。测试在提交栅栏完成后回读计数，检查剔除是否发生。

模式包括 `Orbit`、`Radial gate`、`Wipe`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 77_IndirectCount
.\build\examples\Release\77_IndirectCount.exe
python tools/validate_examples.py --only 77 --exercise --capture
```

主要接口为 `vkCmdDrawIndirectCount`。Android 版通过设备能力检查后可从目录启动。
