# 28 双四元数蒙皮

[全部示例](../README.md) · [上一例](../27_SkeletonPackIndexWeight/README.md) · [下一例](../29_SkinInTexture/README.md)

用实部与对偶部表示骨骼的刚体变换，比较两条顶点计算路径。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 28_SkeletonQuat
.\build\examples\Release\28_SkeletonQuat.exe
```

暂停同一帧后切换 Optimize，再提高 Speed 观察手臂和腿部。模型不应突然翻转。

## 代码导读

在 [SkeletonQuatDemo.cpp](SkeletonQuatDemo.cpp) 中查看 `SetAnimation` 和 `UpdateAnimation`。CPU 将骨骼变换转换成双四元数。顶点阶段按权重组合旋转和平移，依据 Optimize 选择相应的变换计算。

四元数与其相反数表示同一旋转。插值前需处理符号，归一化时要避免零长度。

## 关联文件

- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp)
- [着色器 28_SkeletonQuat](../assets/shaders/28_SkeletonQuat/)
- [obj.vert](../assets/shaders/28_SkeletonQuat/obj.vert)、[obj.frag](../assets/shaders/28_SkeletonQuat/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 28 --frames 12 --capture
```

检查 `build/validation/28_SkeletonQuat.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Anim`（0）、`Optimize`（0、1）、`AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 28 --exercise --frames 36 --logs build/validation/options
```
