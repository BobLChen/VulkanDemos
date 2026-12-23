# 109 高通图像滤波与实际图块尺寸

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Qcom.frag](../assets/shaders/109_BoxFilter/Qcom.frag) · [Reference.frag](../assets/shaders/109_BoxFilter/Reference.frag)

高通路径先检查 RGBA8 的专用滤波位与最大核大小，创建图像处理采样器，调用 textureBoxFilterQCOM，同时查询动态渲染对应的图块尺寸。Windows 版逐纹素求均值，提供参考画面。

## 运行与观察

切换三种核尺寸，最细密区域应先收敛到平均色。手机的面板显示 QCOM 路径和设备实际返回的图块尺寸。

模式包括 `1 x 1`、`4 x 4`、`8 x 8`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 109_BoxFilter
.\build\examples\Release\109_BoxFilter.exe
python tools/validate_examples.py --only 109 --exercise --capture
```

主要接口为 `Box filter / tile properties`。Android 版通过设备能力检查后可从目录启动。
