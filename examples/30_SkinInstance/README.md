# 30 实例化骨骼动画

[全部示例](../README.md) · [上一例](../29_SkinInTexture/README.md) · [下一例](../31_MSAA/README.md)

在一次实例绘制中复用同一角色的网格和动画纹理。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 30_SkinInstance
.\build\examples\Release\30_SkinInstance.exe
```

先调小 Instance，观察单个角色。再逐渐增大数量，暂停 AutoPlay 后改变 Time 查看整体姿态。

## 代码导读

在 [SkinInstanceDemo.cpp](SkinInstanceDemo.cpp) 中查看 `CreateAnimTexture` 和 `Draw`。每个实例携带自己的空间变换和动画参数。顶点着色器将实例数据与骨骼采样结合，生成大规模角色队列。

实例数不能超过已上传的实例记录数量。动画纹理的地址仍按骨骼和帧号计算。

## 关联文件

- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp) · [关键帧合并与纹理生成](../common/SkinAnimation.h)
- [着色器 30_SkinInstance](../assets/shaders/30_SkinInstance/)
- [obj.vert](../assets/shaders/30_SkinInstance/obj.vert)、[obj.frag](../assets/shaders/30_SkinInstance/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 30 --frames 12 --capture
```

检查 `build/validation/30_SkinInstance.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Instance`（1、8000）、`AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 30 --exercise --frames 36 --logs build/validation/options
```
