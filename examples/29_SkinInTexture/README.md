# 29 将骨骼动画烘焙为纹理

[全部示例](../README.md) · [上一例](../28_SkeletonQuat/README.md) · [下一例](../30_SkinInstance/README.md)

用纹理保存不同时间的骨骼姿态，让顶点着色器按帧读取。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 29_SkinInTexture
.\build\examples\Release\29_SkinInTexture.exe
```

暂停 AutoPlay，拖动 Time 到动作前段和末段。观察循环接缝以及手脚的运动方向。

## 代码导读

在 [SkinInTextureDemo.cpp](SkinInTextureDemo.cpp) 中查看 `CreateAnimTexture` 和 `UpdateAnimation`。初始化时遍历动画采样点并打包双四元数。每帧只传入时间或帧索引，着色器用骨骼编号查找对应数据。

姿态纹理保存变换数据。计算地址时要同时考虑骨骼步长和每帧占用的纹素数。

## 关联文件

- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp) · [关键帧合并与纹理生成](../common/SkinAnimation.h)
- [着色器 29_SkinInTexture](../assets/shaders/29_SkinInTexture/)
- [obj.vert](../assets/shaders/29_SkinInTexture/obj.vert)、[obj.frag](../assets/shaders/29_SkinInTexture/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 29 --frames 12 --capture
```

检查 `build/validation/29_SkinInTexture.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 29 --exercise --frames 36 --logs build/validation/options
```
