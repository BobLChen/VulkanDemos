# 129 自定义多重采样解析

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Samples.frag](../assets/shaders/129_CustomResolve/Samples.frag) · [Combine.frag](../assets/shaders/129_CustomResolve/Combine.frag)

第一个片段着色器为每个像素的四个采样点写入不同颜色。区域屏障后进入自定义解析阶段，使用多重采样输入附件自己组合采样值。源管线声明的第二个颜色槽在绘制时留空。

## 运行与观察

比较均值、逐通道最大值和极差三种解析结果。图案刻意放大采样差异，普通固定功能平均会抹去部分亮纹。

模式包括 `Mean`、`Brightest`、`Sample spread`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 129_CustomResolve
.\build\examples\Release\129_CustomResolve.exe
python tools/validate_examples.py --only 129 --exercise --capture
```

主要接口为 `VK_EXT_custom_resolve / unused attachments`。此例使用桌面版 Vulkan SDK 构建。
