# 149 窗口与无窗口呈现能力

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bars.frag](../assets/shaders/149_SurfaceQuery/Bars.frag)

使用 EXT 呈现维护接口读取 FIFO 对应的最小图像数和兼容模式数，并在每帧呈现之后等待围栏。Android 还通过 GOOGLE_surfaceless_query 对比空表面与真实窗口，Windows 在图像数量满足条件时直接以 FIFO Latest Ready 创建交换链，面板标出是否实际选中。

## 运行与观察

前两种模式外环为窗口格式数或模式数，内环为无表面查询结果。第三种显示 FIFO 最小图像数和兼容模式数。没有对应接口的路径标为 n/a。

模式包括 `Formats`、`Modes`、`Queue depth`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 149_SurfaceQuery
.\build\examples\Release\149_SurfaceQuery.exe
python tools/validate_examples.py --only 149 --exercise --capture
```

主要接口为 `EXT_surface_maintenance1 / present fence`。Android 版通过设备能力检查后可从目录启动。
