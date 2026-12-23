# 79 任务着色器与网格簇剔除

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Sea.task](../assets/shaders/79_MeshShading/Sea.task) · [Sea.mesh](../assets/shaders/79_MeshShading/Sea.mesh) · [Sea.frag](../assets/shaders/79_MeshShading/Sea.frag)

任务着色器决定每个网格簇是否生成。每个网格工作组用 32 个线程写入 25 个顶点和 32 个三角形，在 GPU 上实时生成波面。

## 运行与观察

用 Meshlets 检查分块边界，用 Island mask 在任务阶段逐簇裁掉海面边缘。

模式包括 `Ocean`、`Meshlets`、`Island mask`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 79_MeshShading
.\build\examples\Release\79_MeshShading.exe
python tools/validate_examples.py --only 79 --exercise --capture
```

主要接口为 `VK_EXT_mesh_shader`。此例使用桌面版 Vulkan SDK 构建。
