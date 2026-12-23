# 6 用界面控制三角形

[全部示例](../README.md) · [上一例](../5_OptimizeCommandBuffer/README.md) · [下一例](../7_UniformBuffer/README.md)

让控件实际改变模型旋转和渲染通道的清屏颜色。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 6_ImageGUI
.\build\examples\Release\6_ImageGUI.exe
```

打开 AutoRotate，先后把 Degrees per second 拖到正值和负值。修改 Clear color，再点 Reset rotation，检查三角形回正并停止。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `UpdateUI` 和 `SetupCommandBuffers`。旋转速度改变每帧写入的模型矩阵。清屏颜色记录在渲染通道开始命令中，因此颜色变化时需要重新录制命令。

比较控件改变的数据位置，可以判断只需更新缓冲还是需要重录命令。

## 关联文件

- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [界面渲染器](../../Engine/Monkey/Demo/ImageGUIContext.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 6 --frames 12 --capture
```

检查 `build/validation/6_ImageGUI.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 6 --exercise --frames 36 --logs build/validation/options
```
