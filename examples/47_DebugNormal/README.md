# 47 法线方向可视化

[全部示例](../README.md) · [上一例](../46_GeometryHouse/README.md) · [下一例](../48_GeometryOmniShadow/README.md)

将猴头表面的法线绘制成短线，辅助检查网格和变换。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 47_DebugNormal
.\build\examples\Release\47_DebugNormal.exe
```

观察脸颊、耳廓和鼻尖上的线段方向，转动相机检查是否存在朝向内部的异常法线。

## 代码导读

在 [DebugNormalDemo.cpp](DebugNormalDemo.cpp) 中查看 `LoadAssets` 和 `Draw`。先画正常着色的网格，再用几何着色器从顶点向法线方向发射线段。线段起点和网格必须处在同一空间。

对非均匀缩放的对象，要以逆转置矩阵变换法线并重新归一化。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 47_DebugNormal](../assets/shaders/47_DebugNormal/)
- [Line.vert](../assets/shaders/47_DebugNormal/Line.vert)、[Normal.vert](../assets/shaders/47_DebugNormal/Normal.vert)、[Line.frag](../assets/shaders/47_DebugNormal/Line.frag)、[Line.geom](../assets/shaders/47_DebugNormal/Line.geom)、[Normal.frag](../assets/shaders/47_DebugNormal/Normal.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 47 --frames 12 --capture
```

检查 `build/validation/47_DebugNormal.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
