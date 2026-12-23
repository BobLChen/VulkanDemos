# 48 几何着色器全向阴影

[全部示例](../README.md) · [上一例](../47_DebugNormal/README.md) · [下一例](../49_SimpleTessellation/README.md)

通过几何阶段把三角形复制到点光源的六个方向。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 48_GeometryOmniShadow
.\build\examples\Release\48_GeometryOmniShadow.exe
```

调整 Shadow、Bias、Step 与 Light Range，再与 36 号比较点光源阴影的轮廓。

## 代码导读

在 [GeometryOmniShadowDemo.cpp](GeometryOmniShadowDemo.cpp) 中查看 `CreateRenderTarget` 和 `Draw`。几何着色器为不同方向选择矩阵和目标图层，写出立方体深度图。主场景可使用单次比较或 PCF 计算可见度。

六个方向的图层次序、相机朝向和立方体采样约定要一致。需要几何着色器支持。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 48_GeometryOmniShadow](../assets/shaders/48_GeometryOmniShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 48 --frames 12 --capture
```

检查 `build/validation/48_GeometryOmniShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 48 --exercise --frames 36 --logs build/validation/options
```
