# 106 深度裁剪空间和独立钳制

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Ribbons.vert](../assets/shaders/106_ClipVolumes/Ribbons.vert) · [Ribbons.frag](../assets/shaders/106_ClipVolumes/Ribbons.frag)

以相同的裁剪坐标绘制有深度斜率的色带。通过视口扩展选择深度下界，并用独立的深度裁剪开关保留超出区间的几何。

## 运行与观察

红色为负深度，青色位于零到一之间，紫色大于一。逐步切换并调节 Amount，检查两端的保留范围。

模式包括 `Vulkan [0,1]`、`Signed [-1,1]`、`Clamp`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 106_ClipVolumes
.\build\examples\Release\106_ClipVolumes.exe
python tools/validate_examples.py --only 106 --exercise --capture
```

主要接口为 `VK_EXT_depth_clip_control / depth clip enable`。Android 版通过设备能力检查后可从目录启动。
