# 36 多视图全向阴影

[全部示例](../README.md) · [上一例](../35_PCFShadow/README.md) · [下一例](../37_CascadedShadow/README.md)

把点光源的六个观察方向同时写到立方体深度图。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 36_OmniShadow
.\build\examples\Release\36_OmniShadow.exe
```

切换 Simple 和 PCF，调整 Light Range，检查光源周围不同方向的投影和立方体面交界。

## 代码导读

在 [OmniShadowDemo.cpp](OmniShadowDemo.cpp) 中查看 `CreateRenderTarget` 和 `Draw`。为六个方向准备观察投影矩阵，通过多视图掩码选择对应数组层。场景着色时用光源到表面的方向采样深度。

设备需要 multiview 功能。多视图的帧缓冲层数和附件视图覆盖的图层数有不同用途。

当前 CMake 在 Apple 平台跳过此目标。设备扩展见源码中的 `VK_KHR_MULTIVIEW_EXTENSION_NAME`。

## 关联文件

- [着色器 36_OmniShadow](../assets/shaders/36_OmniShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 36 --frames 12 --capture
```

检查 `build/validation/36_OmniShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 36 --exercise --frames 36 --logs build/validation/options
```
