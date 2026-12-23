# 73 动态渲染与多视口构图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Screen.vert](../assets/shaders/73_DynamicRendering/Screen.vert) · [Sunset.frag](../assets/shaders/73_DynamicRendering/Sunset.frag)

直接通过 VkRenderingInfo 指定附件、清除值和渲染范围。图形管线通过 VkPipelineRenderingCreateInfo 声明格式，山景绘制不需要创建 VkRenderPass 或 VkFramebuffer。

## 运行与观察

在全幅、双联和三联画之间切换，比较不同宽高比下太阳的形状。Amount 同时调节山脊起伏和分隔线宽度。公共代码 Lab::Begin 和 Lab::End 记录动态渲染命令。

模式包括 `Panorama`、`Diptych`、`Triptych`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 73_DynamicRendering
.\build\examples\Release\73_DynamicRendering.exe
python tools/validate_examples.py --only 73 --exercise --capture
```

主要接口为 `vkCmdBeginRendering / EndRendering`。Android 版通过设备能力检查后可从目录启动。
