# 40 图形管线统计

[全部示例](../README.md) · [上一例](../39_OcclusionQueries/README.md) · [下一例](../41_ComputeShader/README.md)

在绘制时统计输入图元和不同着色阶段的工作量。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 40_QueryStatistics
.\build\examples\Release\40_QueryStatistics.exe
```

移动观察视角，比较输入装配统计与片元着色统计，留意两者随屏幕覆盖范围变化的差别。

## 代码导读

在 [QueryStatisticsDemo.cpp](QueryStatisticsDemo.cpp) 中查看 `Draw` 和 `SetupCommandBuffers`。用管线统计查询包围场景命令，再将结果按启用的统计位顺序显示到面板。界面中列出顶点、图元与着色器调用数量。

查询结果的宽度、步长和统计位顺序要一致。统计值表示工作量，不能直接换算成执行时间。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 40_QueryStatistics](../assets/shaders/40_QueryStatistics/)
- [Solid.vert](../assets/shaders/40_QueryStatistics/Solid.vert)、[Solid.frag](../assets/shaders/40_QueryStatistics/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 40 --frames 12 --capture
```

检查 `build/validation/40_QueryStatistics.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
