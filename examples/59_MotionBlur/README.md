# 59 速度缓冲与运动模糊

[全部示例](../README.md) · [上一例](../58_Imposter/README.md) · [下一例](../60_DepthPeeling/README.md)

通过相邻帧的变换估计屏幕速度，让风车叶片沿运动方向产生模糊。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 59_MotionBlur
.\build\examples\Release\59_MotionBlur.exe
```

调节 Speed，对比旋转叶片和静止建筑的清晰度，再移动相机观察全局速度变化。

## 代码导读

在 [MotionBlurDemo.cpp](MotionBlurDemo.cpp) 中查看 `VelocityPass` 和 `RenderFinal`。离屏阶段写出场景颜色和速度信息。后处理按速度偏移采样，在运动区域累加相邻颜色。

上一帧与当前帧的矩阵必须对应同一物体。初始化时两者应一致，以避免第一帧出现无意义的拖影。

## 关联文件

- [着色器 59_MotionBlur](../assets/shaders/59_MotionBlur/)
- [combine.vert](../assets/shaders/59_MotionBlur/combine.vert)、[obj.vert](../assets/shaders/59_MotionBlur/obj.vert)、[combine.frag](../assets/shaders/59_MotionBlur/combine.frag)、[obj.frag](../assets/shaders/59_MotionBlur/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 59 --frames 12 --capture
```

检查 `build/validation/59_MotionBlur.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
