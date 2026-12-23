# 141 光追库的稳定着色器组句柄

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Finish.rchit](../assets/shaders/141_RayLibrary/Finish.rchit)

把射线生成、未命中和最近命中三个着色器组预编译为光追管线库。先查询库的组句柄，再链接到可执行管线，逐字节比较链接前后的句柄，最后构建并使用着色器绑定表。

## 运行与观察

面板显示通过比对的组数。三个模式分别切换玉石、金属和轮廓着色。

模式包括 `Jade`、`Gold`、`Edge light`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 141_RayLibrary
.\build\examples\Release\141_RayLibrary.exe
python tools/validate_examples.py --only 141 --exercise --capture
```

主要接口为 `EXT_pipeline_library_group_handles`。此例使用桌面版 Vulkan SDK 构建。
