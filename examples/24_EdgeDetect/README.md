# 24 基于法线的边缘检测

[全部示例](../README.md) · [上一例](../23_OptimizeRenderTarget/README.md) · [下一例](../25_Bloom/README.md)

在屏幕空间比较相邻像素的表面方向，提取小屋的轮廓和折角。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 24_EdgeDetect
.\build\examples\Release\24_EdgeDetect.exe
```

勾选 Debug 比较输入与边缘结果，重点看屋脊、窗框和外轮廓。

## 代码导读

在 [EdgeDetectDemo.cpp](EdgeDetectDemo.cpp) 中查看 `CreateRenderTarget` 和 `Draw`。先把表面信息绘制到离屏纹理，再由 NormalEdge 片元着色器采样邻域。法线差异较大的位置形成明亮边缘。

采样步长应随离屏纹理分辨率变化。平面上的纯颜色变化与几何边缘有不同来源。

## 关联文件

- [着色器 24_EdgeDetect](../assets/shaders/24_EdgeDetect/)
- [NormalEdge.vert](../assets/shaders/24_EdgeDetect/NormalEdge.vert)、[obj.vert](../assets/shaders/24_EdgeDetect/obj.vert)、[NormalEdge.frag](../assets/shaders/24_EdgeDetect/NormalEdge.frag)、[obj.frag](../assets/shaders/24_EdgeDetect/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 24 --frames 12 --capture
```

检查 `build/validation/24_EdgeDetect.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 24 --exercise --frames 36 --logs build/validation/options
```
