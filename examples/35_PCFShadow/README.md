# 35 PCF 软阴影

[全部示例](../README.md) · [上一例](../34_SimpleShadow/README.md) · [下一例](../36_OmniShadow/README.md)

通过多次深度比较的平均值减轻阴影边缘锯齿。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 35_PCFShadow
.\build\examples\Release\35_PCFShadow.exe
```

从 Shadow 切换到 PCF，分别调 Bias 和 Step。比较接触处的自遮挡与远处边缘的平滑程度。

## 代码导读

在 [PCFShadowDemo.cpp](PCFShadowDemo.cpp) 中查看 `UpdateLight` 和 `Draw`。仍然只生成一次阴影深度。主场景的 PCF 片元着色器在投影坐标周围取样，把通过比较的比例用作可见度。

偏移过大会让阴影脱离投影物。采样间距过大也会掩盖细小几何。

## 关联文件

- [着色器 35_PCFShadow](../assets/shaders/35_PCFShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 35 --frames 12 --capture
```

检查 `build/validation/35_PCFShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）、`Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 35 --exercise --frames 36 --logs build/validation/options
```
