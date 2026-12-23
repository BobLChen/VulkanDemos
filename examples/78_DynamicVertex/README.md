# 78 动态顶点输入与光栅状态

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Panel.vert](../assets/shaders/78_DynamicVertex/Panel.vert) · [Panel.frag](../assets/shaders/78_DynamicVertex/Panel.frag)

用一个管线在交错和分离顶点流之间切换。三角形列表中以 0xffff 重启，末顶点提供平面着色值，反向索引配合动态正面定义。

## 运行与观察

切到 Planar 后方片变为菱形。观察反向绕序时每个三角形取色的变化。

模式包括 `Interleaved`、`Planar`、`Opposite winding`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 78_DynamicVertex
.\build\examples\Release\78_DynamicVertex.exe
python tools/validate_examples.py --only 78 --exercise --capture
```

主要接口为 `vkCmdSetVertexInputEXT / extended dynamic state 1 + 2`。Android 版通过设备能力检查后可从目录启动。
