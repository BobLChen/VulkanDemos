# 1 ImGui 窗口与 Vulkan 呈现

[全部示例](../README.md) · [下一例](../2_Triangle/README.md)

从空窗口开始，观察一帧中的控件状态怎样变成 Vulkan 绘制命令。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 1_HelloIMGUI
.\build\examples\Release\1_HelloIMGUI.exe
```

勾选 Another Window，拖动 Progress，再修改 Clear color。子窗口可独立关闭，背景和计数应在操作后保持新值。

## 代码导读

在 [main.cpp](main.cpp) 中查看 `DrawControls` 和 `RecordFrame`。界面状态保存在模块成员中。每帧先生成 ImGui 绘制列表，再将清屏颜色和界面一起录入当前交换链图像的命令缓冲。

本例的 ImGui 着色器以数组形式内嵌在引擎中，因此没有单独的 GLSL 目录。

## 关联文件

- [内嵌着色器](../../Engine/Monkey/Demo/ImageGUIContext.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 1 --frames 12 --capture
```

检查 `build/validation/1_HelloIMGUI.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Another Window`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 1 --exercise --frames 36 --logs build/validation/options
```
