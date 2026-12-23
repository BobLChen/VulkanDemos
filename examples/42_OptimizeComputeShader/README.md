# 42 封装计算管线和描述符

[全部示例](../README.md) · [上一例](../41_ComputeShader/README.md) · [下一例](../43_ComputeParticles/README.md)

用 DVKCompute 重写 41 号的三个图像处理操作。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 42_OptimizeComputeShader
.\build\examples\Release\42_OptimizeComputeShader.exe
```

切换 Filter 的四个选项，与 41 号对应画面对照。检查原图、色彩反转和亮度层次。

## 代码导读

在 [OptimizeComputeShaderDemo.cpp](OptimizeComputeShaderDemo.cpp) 中查看 `ProcessImage` 和 `Draw`。按着色器名称绑定输入和输出存储图像。BindDispatch 负责绑定计算管线和描述符，示例负责决定分派范围以及展示哪张纹理。

封装没有改变工作组大小。修改 GLSL 中的 local_size 时应同步检查 CPU 端的分派尺寸。

## 关联文件

- [着色器 42_OptimizeComputeShader](../assets/shaders/42_OptimizeComputeShader/)
- [ColorInvert.comp](../assets/shaders/42_OptimizeComputeShader/ColorInvert.comp)、[Contrast.comp](../assets/shaders/42_OptimizeComputeShader/Contrast.comp)、[Gamma.comp](../assets/shaders/42_OptimizeComputeShader/Gamma.comp)、[Texture.vert](../assets/shaders/42_OptimizeComputeShader/Texture.vert)、[Texture.frag](../assets/shaders/42_OptimizeComputeShader/Texture.frag)
- [计算管线](../../Engine/Monkey/Demo/DVKCompute.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 42 --frames 12 --capture
```

检查 `build/validation/42_OptimizeComputeShader.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 42 --exercise --frames 36 --logs build/validation/options
```
