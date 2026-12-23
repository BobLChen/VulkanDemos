# 39 遮挡查询

[全部示例](../README.md) · [上一例](../38_IndirectDraw/README.md) · [下一例](../40_QueryStatistics/README.md)

让深度测试结果参与球体的可见性判断。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 39_OcclusionQueries
.\build\examples\Release\39_OcclusionQueries.exe
```

开关 EnableQuery，移动相机，观察被地面遮挡和重新露出的球体。

## 代码导读

在 [OcclusionQueryDemo.cpp](OcclusionQueryDemo.cpp) 中查看 `RenderOcclusions` 和 `RenderSpheres`。先绘制遮挡物并记录查询，再读取通过测试的样本数量，决定是否需要绘制相应球体。两个观察区域便于对照遮挡关系。

读取结果前要确认查询已经完成。使用查询池中的槽位前应按帧正确重置。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 39_OcclusionQueries](../assets/shaders/39_OcclusionQueries/)
- [Line.vert](../assets/shaders/39_OcclusionQueries/Line.vert)、[Simple.vert](../assets/shaders/39_OcclusionQueries/Simple.vert)、[Solid.vert](../assets/shaders/39_OcclusionQueries/Solid.vert)、[Line.frag](../assets/shaders/39_OcclusionQueries/Line.frag)、[Simple.frag](../assets/shaders/39_OcclusionQueries/Simple.frag)、[Solid.frag](../assets/shaders/39_OcclusionQueries/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 39 --frames 12 --capture
```

检查 `build/validation/39_OcclusionQueries.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `EnableQuery`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 39 --exercise --frames 36 --logs build/validation/options
```
