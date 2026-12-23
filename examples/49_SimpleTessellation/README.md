# 49 三种细分域的线框

[全部示例](../README.md) · [上一例](../48_GeometryOmniShadow/README.md) · [下一例](../50_PNTessellation/README.md)

用独立视口比较三角形、四边形和等值线细分。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 49_SimpleTessellation
.\build\examples\Release\49_SimpleTessellation.exe
```

先调 LevelOuter，再调 LevelInner。比较右上角三角形、左下角四边形和右下角等值线的变化。

## 代码导读

在 [SimpleTessellationDemo.cpp](SimpleTessellationDemo.cpp) 中查看 `DrawModel` 和 `Draw`。控制着色器设置内外细分级别并复制控制点。求值着色器从重心坐标或双线性参数计算位置，用颜色标出细分坐标。

等值线示例沿两条相对边插值，需要四个有效控制点。管线设置和控制着色器的输出数量必须一致。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 49_SimpleTessellation](../assets/shaders/49_SimpleTessellation/)

目录还保留历史文件 `Simple.tesc.spv`，仓库中没有对应的 GLSL 源文件。当前示例不加载该文件，重编着色器时也不依赖它。

## 单例验证

```powershell
python tools/validate_examples.py --only 49 --frames 12 --capture
```

检查 `build/validation/49_SimpleTessellation.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
