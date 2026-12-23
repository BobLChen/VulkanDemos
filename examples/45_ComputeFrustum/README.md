# 45 计算着色器视锥剔除

[全部示例](../README.md) · [上一例](../44_ComputeRaytracing/README.md) · [下一例](../46_GeometryHouse/README.md)

用视锥平面筛选球体实例，并在第二个视角观察筛选结果。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 45_ComputeFrustum
.\build\examples\Release\45_ComputeFrustum.exe
```

切换 Compute，并改变主视角。对照两个区域中可见球体的范围，观察穿过视锥边界时的变化。

## 代码导读

在 [ComputeFrustumDemo.cpp](ComputeFrustumDemo.cpp) 中查看 `UpdateFrustumPlanes` 和 `IsInFrustum`。由相机矩阵得到视锥平面，把包围体和这些平面交给计算着色器测试。主机读取可见性记录后决定哪些对象参与绘制。

CPU 读取映射缓冲前，既要使计算写入对主机可见，也要等待对应提交完成。

## 关联文件

- [着色器 45_ComputeFrustum](../assets/shaders/45_ComputeFrustum/)
- [Frustum.comp](../assets/shaders/45_ComputeFrustum/Frustum.comp)、[Solid.vert](../assets/shaders/45_ComputeFrustum/Solid.vert)、[Solid.frag](../assets/shaders/45_ComputeFrustum/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 45 --frames 12 --capture
```

检查 `build/validation/45_ComputeFrustum.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Compute`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 45 --exercise --frames 36 --logs build/validation/options
```
