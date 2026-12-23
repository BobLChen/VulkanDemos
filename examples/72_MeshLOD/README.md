# 72 网格简化与细节层级

[全部示例](../README.md) · [上一例](../71_ShuffleIntrinsics/README.md)

为同一个猴头模型准备多组索引，比较三角形预算与轮廓保真度。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 72_MeshLOD
.\build\examples\Release\72_MeshLOD.exe
```

将 LOD 从 0 拖到 14，观察耳朵、眼窝和鼻子的轮廓，结合面板中的几何统计比较各级。

## 代码导读

在 [MeshLodDemo.cpp](MeshLodDemo.cpp) 中查看 `ProcessMesh` 和 `Draw`。先用 meshoptimizer 重排顶点和索引，优化顶点缓存、过度绘制与顶点读取。随后按目标数量生成不同简化程度的索引数据。

简化函数返回实际生成的索引数量。绘制时使用实际返回值，并确保当前层级在数组范围内。

## 关联文件

- [着色器 72_MeshLOD](../assets/shaders/72_MeshLOD/)
- [obj.vert](../assets/shaders/72_MeshLOD/obj.vert)、[obj.frag](../assets/shaders/72_MeshLOD/obj.frag)
- [网格简化](simplifier.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 72 --frames 12 --capture
```

检查 `build/validation/72_MeshLOD.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `LOD`（0 至 14）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 72 --exercise --frames 36 --logs build/validation/options
```
