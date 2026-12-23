# 117 四线程组投票与强制控制流汇合

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/117_QuadControl/Scene.frag)

启用完整四线程组及其导数规则，声明分支后最大程度重新汇合。按四个相邻片元分别计算任一命中和全部命中的投票。

## 运行与观察

Any 扩张被覆盖的像素，Mixed only 只标出组内覆盖结果不一致的边界。

模式包括 `Coverage`、`Any`、`Mixed only`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 117_QuadControl
.\build\examples\Release\117_QuadControl.exe
python tools/validate_examples.py --only 117 --exercise --capture
```

主要接口为 `Quad control / maximal reconvergence`。此例使用桌面版 Vulkan SDK 构建。
