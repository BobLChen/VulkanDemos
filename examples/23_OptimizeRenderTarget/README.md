# 23 封装离屏目标与四色滤镜

[全部示例](../README.md) · [上一例](../22_RenderTarget/README.md) · [下一例](../24_EdgeDetect/README.md)

将离屏附件和渲染通道封装为 DVKRenderTarget，保留一条便于追踪的 CGA 滤镜路径。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 23_OptimizeRenderTarget
.\build\examples\Release\23_OptimizeRenderTarget.exe
```

观察小屋的黑色背景、青色、洋红和白色阶梯。对照 22 号中相同滤镜的效果。

## 代码导读

在 [OptimizeRenderTarget.cpp](OptimizeRenderTarget.cpp) 中查看 `CreateRenderTarget` 和 `Draw`。场景结束后将颜色附件改为可采样布局。全屏材质使用 22 号的 CGA 着色器，把输入映射到有限的颜色集合。

这里固定使用四色滤镜。场景材质与最终全屏材质需要分别使用对应的渲染通道。

## 关联文件

- [着色器 22_RenderTarget](../assets/shaders/22_RenderTarget/)
- [FilterCGAColorspace.vert](../assets/shaders/22_RenderTarget/FilterCGAColorspace.vert)、[FilterCGAColorspace.frag](../assets/shaders/22_RenderTarget/FilterCGAColorspace.frag)
- [渲染目标](../../Engine/Monkey/Demo/DVKRenderTarget.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 23 --frames 12 --capture
```

检查 `build/validation/23_OptimizeRenderTarget.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
