# 27 打包骨骼索引和权重

[全部示例](../README.md) · [上一例](../26_SkeletonMatrix4x4/README.md) · [下一例](../28_SkeletonQuat/README.md)

降低顶点携带蒙皮信息的开销，观察打包前后同一动画的差异。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 27_SkeletonPackIndexWeight
.\build\examples\Release\27_SkeletonPackIndexWeight.exe
```

关闭 AutoPlay，停在和 26 号相同的时间，观察关节边缘及快速变化的骨骼。

## 代码导读

在 [SkeletonPackIndexWeightDemo.cpp](SkeletonPackIndexWeightDemo.cpp) 中查看 `SetAnimation` 和 `UpdateAnimation`。加载网格时将骨骼索引和权重编码到紧凑的顶点属性中。顶点着色器通过移位和掩码解码数据，随后计算蒙皮矩阵。

三个无符号 32 位分量分别存放四个 8 位索引和两组 16 位权重。顶点输入使用 `uvec3`，避免整数先转为浮点数时丢失低位。解包后按四个权重的总和归一化。

## 关联文件

- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp)
- [着色器 27_SkeletonPackIndexWeight](../assets/shaders/27_SkeletonPackIndexWeight/)
- [obj.vert](../assets/shaders/27_SkeletonPackIndexWeight/obj.vert)、[obj.frag](../assets/shaders/27_SkeletonPackIndexWeight/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 27 --frames 12 --capture
```

检查 `build/validation/27_SkeletonPackIndexWeight.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Anim`（0）、`AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 27 --exercise --frames 36 --logs build/validation/options
```
