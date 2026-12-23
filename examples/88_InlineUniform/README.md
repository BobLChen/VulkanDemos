# 88 内联常量块与模板更新

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Cloud.frag](../assets/shaders/88_InlineUniform/Cloud.frag)

把两组 vec4 的原始 32 字节直接保存在描述符集中。这里描述符数量按字节计算，用更新模板填充整块数据。

## 运行与观察

切换清晨、黄昏和红外调色。所有渐变参数来自内联块。

模式包括 `Dawn`、`Dusk`、`Infrared`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 88_InlineUniform
.\build\examples\Release\88_InlineUniform.exe
python tools/validate_examples.py --only 88 --exercise --capture
```

主要接口为 `inlineUniformBlock / descriptor update template`。Android 版通过设备能力检查后可从目录启动。
