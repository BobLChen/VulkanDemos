# 32 屏幕空间快速近似抗锯齿

[全部示例](../README.md) · [上一例](../31_MSAA/README.md) · [下一例](../33_InstanceDraw/README.md)

在离屏球体图像上执行 FXAA，从最终像素亮度估计边缘。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 32_FXAA
.\build\examples\Release\32_FXAA.exe
```

打开 Auto Spin，逐项切换 Quality，观察斜线连续性和细节锐度。与 31 号比较。

## 代码导读

在 [FXAADemo.cpp](FXAADemo.cpp) 中查看 `GenerateLineSphere` 和 `CreateMaterials`。先将细线球体写入单样本离屏目标，再选择不同质量的片元着色器，沿检测到的边缘方向采样并混合颜色。

邻域采样偏移依赖输入纹理的倒数尺寸。过大的偏移会把分离的线条混在一起。

## 关联文件

- [着色器 32_FXAA](../assets/shaders/32_FXAA/)

## 单例验证

```powershell
python tools/validate_examples.py --only 32 --frames 12 --capture
```

检查 `build/validation/32_FXAA.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）、`Quality`（0 至 4）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 32 --exercise --frames 36 --logs build/validation/options
```
