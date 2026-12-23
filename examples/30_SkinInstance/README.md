# 30 实例化骨骼动画

[全部示例](../README.md) · [上一例](../29_SkinInTexture/README.md) · [下一例](../31_MSAA/README.md)

在一次实例绘制中复用同一角色的网格和动画纹理。

![30 · 实例化骨骼动画 · Windows](../../preview/30_SkinInstance.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![30 · 实例化骨骼动画 · Android](../../preview/30_SkinInstance_Android.png)

</details>

## 工作原理

一群角色可以共用同一张姿态纹理和同一份网格。每个实例只需提供自身的刚体变换和动画起点。顶点阶段先求局部姿态，再把蒙皮结果放进对应实例的世界位置，于是同一批绘制可以出现不同动作相位。

## 实现步骤

### 1. 共享烘焙结果

复用 29 号的动画生成函数，并传入实例路径使用的朝向选项。把所有姿态按统一的骨骼步幅排布，后续按整数纹素地址取值。 [SkinInstanceDemo.cpp · L184–193](SkinInstanceDemo.cpp#L184-L193)

### 2. 排列队形

预留 8000 条记录。前 45 个按九列分排，交错横向位置并用横向偏移的平方形成弧形纵深。更多实例向后方扩展。默认只画前 45 个，便于看清个体。 [SkinInstanceDemo.cpp · L230–250](SkinInstanceDemo.cpp#L230-L250)

### 3. 写入每实例数据

每条记录用八个浮点数存旋转和平移的双四元数，第九个数是随机关键帧换算的纹素偏移。随机量以整帧为单位，不能落到一根骨骼中间。 [SkinInstanceDemo.cpp · L259–271](SkinInstanceDemo.cpp#L259-L271)

### 4. 叠加动画相位

加上当前公共播放位置，再对全部有效动画纹素数取余。这样不同起点都能回绕，末行补齐的未用纹素不会被当成新姿态。 [obj.vert · L146–156](../assets/shaders/30_SkinInstance/obj.vert#L146-L156)

```glsl
int animIndex = int(inInstanceAnim) + int(paramData.animIndex.z);
animIndex = animIndex % max(int(paramData.animIndex.w), 1);

// skin info
ivec4 skinIndex   = UnPackUInt32To4Byte(inSkinPack.x);
ivec2 skinWeight0 = UnPackUInt32To2Short(inSkinPack.y);
ivec2 skinWeight1 = UnPackUInt32To2Short(inSkinPack.z);
vec4 skinWeight = vec4(skinWeight0, skinWeight1);
skinWeight /= max(dot(skinWeight, vec4(1.0)), 1.0);

mat2x4 dualQuat = CalcDualQuat(skinIndex, skinWeight, animIndex);
```

### 5. 将角色摆到场景中

局部蒙皮完成后再用实例双四元数处理位置和法线，最后乘相机矩阵。把实例平移放在蒙皮之前会让角色绕错误的中心摆动。 [obj.vert · L162–170](../assets/shaders/30_SkinInstance/obj.vert#L162-L170)

## 动手验证

先调小 Instance，观察单个角色。再逐渐增大数量，暂停 AutoPlay 后改变 Time 查看整体姿态。

**对照实验**　先只显示 1 个，再调到 9 和 45，观察队形如何扩展。暂停播放后改变 Time，所有角色的公共时间一起改变，但实例之间的相位差仍然保留。

**排查方法**　角色位置全部重叠时查实例输入的更新频率与 9 个 float 的步幅。动作在循环点错乱时检查回绕长度是否误用了纹理宽乘高。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 30_SkinInstance
.\build\examples\Release\30_SkinInstance.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 30 --frames 12
```

## 关联文件

- [主程序](SkinInstanceDemo.cpp)
- [早期版本的操作动画](../../preview/32_SkinInstance.gif)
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
