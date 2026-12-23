# 74 时间线信号量与同步 2

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spectrum.comp](../assets/shaders/74_TimelineSubmission/Spectrum.comp) · [Scope.frag](../assets/shaders/74_TimelineSubmission/Scope.frag)

计算着色器生成 128 段合成波形。两次提交用同一个时间线信号量传递依赖，第二次在 COPY 阶段等待奇数值，然后用 CopyCommands2 把频谱交给片元阶段。

## 运行与观察

观察面板中的时间线值，每帧应递增两次。测试会从设备读回计数器并核对最终偶数值。波形由 GPU 合成，无需音频输入。

模式包括 `Radial analyser`、`Equalizer`、`Stereo waveform`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 74_TimelineSubmission
.\build\examples\Release\74_TimelineSubmission.exe
python tools/validate_examples.py --only 74 --exercise --capture
```

主要接口为 `vkQueueSubmit2 / vkCmdCopyBuffer2`。Android 版通过设备能力检查后可从目录启动。
