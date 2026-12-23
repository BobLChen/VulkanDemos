# 46 几何着色器生成小屋

[全部示例](../README.md) · [上一例](../45_ComputeFrustum/README.md) · [下一例](../47_DebugNormal/README.md)

从少量点输入生成具有屋顶和墙面的彩色图元。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 46_GeometryHouse
.\build\examples\Release\46_GeometryHouse.exe
```

观察分布在四个位置的小屋，逐个检查屋顶尖角和下方矩形的相对位置。

## 代码导读

在 [GeometryHouseDemo.cpp](GeometryHouseDemo.cpp) 中查看 `LoadAssets` 和 `Draw`。顶点阶段提供基准点和颜色，几何阶段围绕每个输入点发射多个顶点并组装成三角形条带，片元阶段插值颜色。

几何着色器声明的最大输出顶点数要覆盖每次调用的发射数量，独立图元需要正确结束。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 46_GeometryHouse](../assets/shaders/46_GeometryHouse/)
- [Point.vert](../assets/shaders/46_GeometryHouse/Point.vert)、[Point.frag](../assets/shaders/46_GeometryHouse/Point.frag)、[Point.geom](../assets/shaders/46_GeometryHouse/Point.geom)

## 单例验证

```powershell
python tools/validate_examples.py --only 46 --frames 12 --capture
```

检查 `build/validation/46_GeometryHouse.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
