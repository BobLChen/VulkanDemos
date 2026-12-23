# 70 有符号距离场字体

[全部示例](../README.md) · [上一例](../69_TileBasedForwardRendering/README.md) · [下一例](../71_ShuffleIntrinsics/README.md)

用距离纹理绘制可调边缘、描边、发光和阴影的字符。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 70_SDFFont
.\build\examples\Release\70_SDFFont.exe
```

在 Type 中依次选择 Normal、Outline、Glow 和 Shadow。调整 Distance、Smooth 及对应颜色，检查小字号和大字号边缘。

## 代码导读

在 [SDFFontDemo.cpp](SDFFontDemo.cpp) 中查看 `UpdateUI` 和 `Draw`。片元阶段从 sdf.png 读取轮廓距离，根据阈值和平滑宽度估算像素覆盖率，再按所选样式合成颜色。

距离值用于数值比较。阈值和平滑宽度会同时改变轮廓粗细，建议固定其中一项再调整另一项。

## 关联文件

- [着色器 70_SDFFont](../assets/shaders/70_SDFFont/)
- [texture.vert](../assets/shaders/70_SDFFont/texture.vert)、[texture.frag](../assets/shaders/70_SDFFont/texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 70 --frames 12 --capture
```

检查 `build/validation/70_SDFFont.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Type`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 70 --exercise --frames 36 --logs build/validation/options
```
