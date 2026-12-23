# 53 计算着色器屏幕空间环境光遮蔽

[全部示例](../README.md) · [上一例](../52_HDRPipeline/README.md) · [下一例](../54_ThreadedRendering/README.md)

利用屏幕深度估计接触阴影，观察小屋墙角和屋檐下的遮蔽。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 53_SSAO
.\build\examples\Release\53_SSAO.exe
```

把 Model 依次设为 0、1、2，分别查看合成、原图和遮蔽。调整 Screenspace Diameter 对比阴影宽度。

## 代码导读

在 [SSAODemo.cpp](SSAODemo.cpp) 中查看 `PrepareDepthPass` 和 `BlurAndUpsamplePass`。深度准备阶段写出线性深度和分层纹理，随后计算低分辨率遮蔽，再按深度差异模糊、上采样并与原色相乘。

连续分派之间要保证写入可见。边缘工作组即使越过图像，也要让全部线程到达组内屏障后再跳过无效写入。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 53_SSAO](../assets/shaders/53_SSAO/)

## 单例验证

```powershell
python tools/validate_examples.py --only 53 --frames 12 --capture
```

检查 `build/validation/53_SSAO.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Model`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 53 --exercise --frames 36 --logs build/validation/options
```
