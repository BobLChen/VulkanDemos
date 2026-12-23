# 107 最小纹理层级与边框分量映射

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Mips.frag](../assets/shaders/107_MinimumLod/Mips.frag)

同一纹理创建三种最低层级视图。采样器请求第零层，硬件仍受视图最小值约束。桌面版另通过边框颜色分量映射指定边缘。

## 运行与观察

逐级限制高分辨率纹理，细格先消失，粗格随后变成平均色。增加 Amount 显示采样边框。

模式包括 `All levels`、`LOD 2.5`、`LOD 5`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 107_MinimumLod
.\build\examples\Release\107_MinimumLod.exe
python tools/validate_examples.py --only 107 --exercise --capture
```

主要接口为 `VK_EXT_image_view_min_lod`。Android 版通过设备能力检查后可从目录启动。
