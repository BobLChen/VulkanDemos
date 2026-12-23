# 37 四级级联阴影

[全部示例](../README.md) · [上一例](../36_OmniShadow/README.md) · [下一例](../38_IndirectDraw/README.md)

将不同覆盖范围的阴影投影放入一张四分区图集。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 37_CascadedShadow
.\build\examples\Release\37_CascadedShadow.exe
```

打开 Debug，并通过 Camera 切换观察视角。逐级改变 Level1 到 Level4，检查边界和图集占用。

## 代码导读

在 [CascadedShadowDemo.cpp](CascadedShadowDemo.cpp) 中查看 `UpdateCascade` 和 `GetActiveCamera`。按观察距离构造四个视锥，转到光源空间后把投影范围吸附到阴影纹素。主场景依据距离选择相应分区。

每个分区的有效宽度是整张图集的一半。分割距离需要递增，纹素对齐只作用于投影平面。

## 关联文件

- [着色器 37_CascadedShadow](../assets/shaders/37_CascadedShadow/)
- [级联与视锥计算](../common/ShadowCascades.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 37 --frames 12 --capture
```

检查 `build/validation/37_CascadedShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）、`Camera`（0 至 5）、`Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 37 --exercise --frames 36 --logs build/validation/options
```
