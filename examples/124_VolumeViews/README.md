# 124 三维图像切片视图与通用布局

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Volume.comp](../assets/shaders/124_VolumeViews/Volume.comp)

用扩展的64位图像标志创建三维图像。第六层作为二维视图，第四至第十一层作为三维存储视图。上传和读取都保持通用布局，额外查询当前队列的最优传输粒度。

## 运行与观察

对比固定切片、横向分带采样八层以及混合结果。Amount 调整混合比例。

模式包括 `Plane 6`、`Volume window`、`Combine`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 124_VolumeViews
.\build\examples\Release\124_VolumeViews.exe
python tools/validate_examples.py --only 124 --exercise --capture
```

主要接口为 `3D sliced views / unified layouts / extended flags`。此例使用桌面版 Vulkan SDK 构建。
