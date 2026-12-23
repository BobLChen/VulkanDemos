# 22 离屏渲染与滤镜库

[全部示例](../README.md) · [上一例](../21_Stencil/README.md) · [下一例](../23_OptimizeRenderTarget/README.md)

先渲染带贴图的小屋，再把离屏颜色作为全屏滤镜的输入。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 22_RenderTarget
.\build\examples\Release\22_RenderTarget.exe
```

从 Filter 中选择不同后处理。先试亮度和对比度，再试球面折射，将 Radius 拖至最小检查边界。

## 代码导读

在 [RenderTargetDemo.cpp](RenderTargetDemo.cpp) 中查看 `UpdateFilterParams` 和 `Draw`。场景管线把颜色和深度写入离屏附件。第二次绘制绑定选中的滤镜管线，采样颜色纹理并把结果写入交换链。

不同滤镜的参数块大小和字段顺序可能不同。新增滤镜时需同时注册着色器、控件和参数上传。

## 关联文件

- [着色器 22_RenderTarget](../assets/shaders/22_RenderTarget/)

## 单例验证

```powershell
python tools/validate_examples.py --only 22 --frames 12 --capture
```

检查 `build/validation/22_RenderTarget.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 30）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 22 --exercise --frames 36 --logs build/validation/options
```
