# 21 模板缓冲与遮罩

[全部示例](../README.md) · [上一例](../20_Material/README.md) · [下一例](../22_RenderTarget/README.md)

利用模板值限定后续模型绘制的可见区域。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 21_Stencil
.\build\examples\Release\21_Stencil.exe
```

调整 Position 和 Scale，让遮罩与小屋重叠。再改变 Color 和 Pow，观察轮廓附近的变化。

## 代码导读

在 [StencilDemo.cpp](StencilDemo.cpp) 中查看 `LoadAssets` 和 `Draw`。先在绘制时写入模板参考值，再通过不同的比较条件选择后续片元。模板测试和深度测试共同决定哪些像素可以着色。

排查遮罩残留时检查清屏值、比较掩码和写入掩码，也要检查正反面使用的模板状态。

## 关联文件

- [着色器 21_Stencil](../assets/shaders/21_Stencil/)
- [obj.vert](../assets/shaders/21_Stencil/obj.vert)、[ray.vert](../assets/shaders/21_Stencil/ray.vert)、[obj.frag](../assets/shaders/21_Stencil/obj.frag)、[ray.frag](../assets/shaders/21_Stencil/ray.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 21 --frames 12 --capture
```

检查 `build/validation/21_Stencil.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
