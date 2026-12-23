# 60 深度剥离透明合成

[全部示例](../README.md) · [上一例](../59_MotionBlur/README.md) · [下一例](../61_CPURayTracing/README.md)

分层捕获透明模型的前后表面，观察重叠几何的合成顺序。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 60_DepthPeeling
.\build\examples\Release\60_DepthPeeling.exe
```

把 Debug 设为 0 查看合成结果，1 查看底图，2 到 6 分别检查五个剥离层。轻微改变 Bias，检查轮廓处的重复表面或缺口。

## 代码导读

在 [DepthPeelingDemo.cpp](DepthPeelingDemo.cpp) 中查看 `OpaquePass` 和 `PeelPass`。先得到不透明背景，再以先前的深度为阈值逐层剥离龙模型。最终全屏阶段按顺序合成保存的颜色层。

复用深度纹理前要完成上一轮采样。固定层数只能表示有限的重叠深度。

## 关联文件

- [着色器 60_DepthPeeling](../assets/shaders/60_DepthPeeling/)
- [combine.vert](../assets/shaders/60_DepthPeeling/combine.vert)、[obj.vert](../assets/shaders/60_DepthPeeling/obj.vert)、[peel.vert](../assets/shaders/60_DepthPeeling/peel.vert)、[combine.frag](../assets/shaders/60_DepthPeeling/combine.frag)、[obj.frag](../assets/shaders/60_DepthPeeling/obj.frag)、[peel.frag](../assets/shaders/60_DepthPeeling/peel.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 60 --frames 12 --capture
```

检查 `build/validation/60_DepthPeeling.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 6）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 60 --exercise --frames 36 --logs build/validation/options
```
