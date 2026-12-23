# 140 快门采样与带时间的射线

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Shutter.rgen](../assets/shaders/140_MotionBlur/Shutter.rgen) · [Light.rchit](../assets/shaders/140_MotionBlur/Light.rchit)

同一帧内模拟相机横移。用 traceRayMotionNV 给每条射线传入快门时间，最近命中着色器读取 gl_CurrentRayTimeNV 来改变光源方向。19 个实例使用静态变换。

## 运行与观察

先观察快门两端的视差和明暗，再观察八个时间样本平均后的拖影。这里演示相机与光照运动，不依赖运动实例结构。

模式包括 `Shutter open`、`Shutter close`、`Eight time samples`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 140_MotionBlur
.\build\examples\Release\140_MotionBlur.exe
python tools/validate_examples.py --only 140 --exercise --capture
```

主要接口为 `NV_ray_tracing_motion_blur`。此例使用桌面版 Vulkan SDK 构建。
