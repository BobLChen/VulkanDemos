# 101 光追管线、着色器绑定表与位置获取

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Camera.rgen](../assets/shaders/101_TracePipeline/Camera.rgen) · [Sky.rmiss](../assets/shaders/101_TracePipeline/Sky.rmiss) · [Crystal.rchit](../assets/shaders/101_TracePipeline/Crystal.rchit)

使用射线生成、未命中、最近命中三组着色器，按设备对齐要求构造着色器绑定表。最近命中阶段直接向加速结构获取顶点，计算世界空间法线。

## 运行与观察

Direct 使用直接调用，Indirect 2 把绑定表地址和调度尺寸放在缓冲区。最后一档显示逐三角形法线和边线。

模式包括 `Direct`、`Indirect 2`、`Triangle normals`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 101_TracePipeline
.\build\examples\Release\101_TracePipeline.exe
python tools/validate_examples.py --only 101 --exercise --capture
```

主要接口为 `Ray tracing pipeline / position fetch / maintenance1`。此例使用桌面版 Vulkan SDK 构建。
