# 110 一次提交多组绘制与实际图元计数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Braid.vert](../assets/shaders/110_MultiDraw/Braid.vert) · [Braid.frag](../assets/shaders/110_MultiDraw/Braid.frag)

在一次多绘制调用中提交长度不同的顶点区间。通过第三版扩展动态状态选择面填充方式和颜色写掩码。查询池以 maintenance9 重置标志创建，实测结果与 CPU 计算的图元总数逐帧比较。

## 运行与观察

观察面板中两个图元数是否相等。切换线框后数量应保持一致，第三档关闭红通道。

模式包括 `Streams`、`Outline`、`Green + blue`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 110_MultiDraw
.\build\examples\Release\110_MultiDraw.exe
python tools/validate_examples.py --only 110 --exercise --capture
```

主要接口为 `VK_EXT_multi_draw / primitivesGeneratedQuery`。此例使用桌面版 Vulkan SDK 构建。
