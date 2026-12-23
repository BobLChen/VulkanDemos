# 10 同一网格的三条图形管线

[全部示例](../README.md) · [上一例](../9_LoadMesh/README.md) · [下一例](../11_Texture/README.md)

在三个视口中重复绘制相同几何，比较不同管线状态和着色结果。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 10_Pipelines
.\build\examples\Release\10_Pipelines.exe
```

调整 Intensity，并打开 AutoRotate。对比三个视口中轮廓、亮度和线框的变化。

## 代码导读

在 [Pipelines.cpp](Pipelines.cpp) 中查看 `CreatePipelines` 和 `SetupCommandBuffers`。每次绘制选择一组顶点和片元着色器，同时设置对应视口。三次绘制复用猴头模型，便于隔离着色差异。

创建阶段确定固定管线状态。视口等动态状态则在命令缓冲中针对每次绘制单独设置。

## 关联文件

- [着色器 10_Pipelines](../assets/shaders/10_Pipelines/)
- [pipeline0.vert](../assets/shaders/10_Pipelines/pipeline0.vert)、[pipeline1.vert](../assets/shaders/10_Pipelines/pipeline1.vert)、[pipeline2.vert](../assets/shaders/10_Pipelines/pipeline2.vert)、[pipeline0.frag](../assets/shaders/10_Pipelines/pipeline0.frag)、[pipeline1.frag](../assets/shaders/10_Pipelines/pipeline1.frag)、[pipeline2.frag](../assets/shaders/10_Pipelines/pipeline2.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 10 --frames 12 --capture
```

检查 `build/validation/10_Pipelines.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 10 --exercise --frames 36 --logs build/validation/options
```
