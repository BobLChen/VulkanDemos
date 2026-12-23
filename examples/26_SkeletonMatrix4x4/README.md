# 26 矩阵骨骼蒙皮

[全部示例](../README.md) · [上一例](../25_Bloom/README.md) · [下一例](../27_SkeletonPackIndexWeight/README.md)

用逐骨骼的四阶矩阵变换角色顶点，建立后续压缩示例的参考画面。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 26_SkeletonMatrix4x4
.\build\examples\Release\26_SkeletonMatrix4x4.exe
```

当前模型只有第 0 个动作。暂停 AutoPlay 后拖动 Time。观察肩、肘和膝盖附近的形变。

## 代码导读

在 [SkeletonMatrix4x4Demo.cpp](SkeletonMatrix4x4Demo.cpp) 中查看 `SetAnimation` 和 `UpdateAnimation`。从动画通道计算骨骼姿态，组合绑定姿态的逆变换，将矩阵数组上传给顶点着色器并按顶点权重混合。

比较其他蒙皮算法时固定相同动画与时间，避免把不同姿态误判成压缩误差。

## 关联文件

- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp)
- [着色器 26_SkeletonMatrix4x4](../assets/shaders/26_SkeletonMatrix4x4/)
- [obj.vert](../assets/shaders/26_SkeletonMatrix4x4/obj.vert)、[obj.frag](../assets/shaders/26_SkeletonMatrix4x4/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 26 --frames 12 --capture
```

检查 `build/validation/26_SkeletonMatrix4x4.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Anim`（0）、`AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 26 --exercise --frames 36 --logs build/validation/options
```
