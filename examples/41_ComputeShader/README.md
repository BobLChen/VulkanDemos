# 41 计算着色器图像处理

[全部示例](../README.md) · [上一例](../40_QueryStatistics/README.md) · [下一例](../42_OptimizeComputeShader/README.md)

用独立的计算管线生成对比度、伽马和反色结果。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 41_ComputeShader
.\build\examples\Release\41_ComputeShader.exe
```

在 Filter 中切换 Original、Contrast、Gamma 和 ColorInvert，检查画面的最右列和最下行。

## 代码导读

在 [ComputeShaderDemo.cpp](ComputeShaderDemo.cpp) 中查看 `ProcessImage` 和 `Draw`。原图作为只读存储图像，三个输出分别交给不同的计算着色器。每个工作组处理 16×16 个像素，图形管线显示选中的结果。

工作组数量向上取整，边缘线程先检查读写坐标，避免漏掉不足一个工作组的像素。

## 关联文件

- [着色器 41_ComputeShader](../assets/shaders/41_ComputeShader/)
- [ColorInvert.comp](../assets/shaders/41_ComputeShader/ColorInvert.comp)、[Contrast.comp](../assets/shaders/41_ComputeShader/Contrast.comp)、[Gamma.comp](../assets/shaders/41_ComputeShader/Gamma.comp)、[Texture.vert](../assets/shaders/41_ComputeShader/Texture.vert)、[Texture.frag](../assets/shaders/41_ComputeShader/Texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 41 --frames 12 --capture
```

检查 `build/validation/41_ComputeShader.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 41 --exercise --frames 36 --logs build/validation/options
```
