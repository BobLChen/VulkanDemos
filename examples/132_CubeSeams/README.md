# 132 立方体贴图接缝

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Cube.frag](../assets/shaders/132_CubeSeams/Cube.frag)

同一张六面贴图绑定两种线性采样器，第二个采样器禁止跨面过滤。通过 NVX 接口查询两组图像视图和采样器的句柄并比较。

## 运行与观察

旋转反射球，比较接缝处是否出现颜色过渡。差值模式只点亮过滤结果不同的位置。

模式包括 `Seamless`、`Clamp faces`、`Difference`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 132_CubeSeams
.\build\examples\Release\132_CubeSeams.exe
python tools/validate_examples.py --only 132 --exercise --capture
```

主要接口为 `EXT_non_seamless_cube_map / NVX_image_view_handle`。此例使用桌面版 Vulkan SDK 构建。
