# 92 片元降级与终止

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/92_HelperInvocations/Scene.frag)

在片元阶段分别使用降级为辅助调用与立即结束调用。导数计算安排在分支之前。两种模式使用互补掩码，便于对照覆盖范围。

## 运行与观察

Demote 保留圆内，Terminate 保留圆外。被移除的区域露出清屏色。

模式包括 `Solid`、`Demote`、`Terminate`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 92_HelperInvocations
.\build\examples\Release\92_HelperInvocations.exe
python tools/validate_examples.py --only 92 --exercise --capture
```

主要接口为 `shaderDemoteToHelperInvocation / shaderTerminateInvocation`。Android 版通过设备能力检查后可从目录启动。
