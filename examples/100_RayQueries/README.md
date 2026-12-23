# 100 光线查询与实例级阴影

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Crystals.comp](../assets/shaders/100_RayQueries/Crystals.comp)

使用三角形底层加速结构与 19 个实例构建顶层加速结构。在计算着色器中跟踪主光线，再从地板发出终遇即止的阴影查询。

## 运行与观察

对比晶面、阴影掩码、实例编号。相机绕场景旋转，Amount 调节视点高度。

模式包括 `Facets`、`Shadow mask`、`Instance ID`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 100_RayQueries
.\build\examples\Release\100_RayQueries.exe
python tools/validate_examples.py --only 100 --exercise --capture
```

主要接口为 `VK_KHR_ray_query / VK_KHR_acceleration_structure`。Android 版通过设备能力检查后可从目录启动。
