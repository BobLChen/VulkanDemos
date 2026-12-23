# 33 实例化绘制

[全部示例](../README.md) · [上一例](../32_FXAA/README.md) · [下一例](../34_SimpleShadow/README.md)

用单份网格和多条实例属性绘制大量模型，减少重复绑定。

![33 · 实例化绘制 · Windows](../../preview/33_InstanceDraw.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![33 · 实例化绘制 · Android](../../preview/33_InstanceDraw_Android.png)

</details>

## 工作原理

让两万个物体共用一份蜥蜴法师网格，变化量只有各自的旋转和平移。把这些变换做成按实例推进的第二组输入，GPU 在重复读取同一套顶点时就能获得不同姿态。画面中的六条旋臂来自实例分布公式。

## 实现步骤

### 1. 载入共享网格

从低多边形 OBJ 取位置、法线和 UV。顶点属性随顶点编号推进，后续的实例属性只在切换实例时推进。多实例不会复制模型文件。 [InstanceDrawDemo.cpp · L147–184](InstanceDrawDemo.cpp#L147-L184)

### 2. 排出六条旋臂

用 `i % 6` 选择起始角，再让角度随编号向外旋转。半径与归一化编号的平方根成正比，使更大的外圈分到更多点。高度扰动和横纵比例让各臂具有层次。 [InstanceDrawDemo.cpp · L190–197](InstanceDrawDemo.cpp#L190-L197)

```cpp
for (int32 i = 0; i < INSTANCE_COUNT; ++i)
{
    // Split the cloud into six helical arms. Instance zero stays at the origin.
    float u = float(i) / float(INSTANCE_COUNT - 1);
    float radius = 205.0f * std::sqrt(u);
    float angle = (i % 6) * (PI / 3.0f) + 5.7f * u + 0.18f * std::sin(5.0f * i);
    Vector3 translate(radius * std::cos(angle), radius * std::sin(angle) * 0.78f,
        25.0f * std::sin(angle * 3.0f) + 15.0f * std::cos(i * 0.37f) - 15.0f);
```

### 3. 压缩刚体变换

对每个实例取旋转四元数，再把平移编码到对偶部。八个 float 连续写入。20480 条记录的变换数据为 `20480 × 8 × 4 = 655360` 字节，即 640 KB。 [InstanceDrawDemo.cpp · L200–221](InstanceDrawDemo.cpp#L200-L221)

### 4. 区分点和方向

组合两条四分量输入，变换顶点位置时带上平移，变换法线时只使用旋转。随后应用全局模型矩阵和相机矩阵，保持每个实例内部的光照方向正确。 [obj.vert · L43–51](../assets/shaders/33_InstanceDraw/obj.vert#L43-L51)

### 5. 发出实例绘制

在网格循环中绑定材质并调用 `BindDrawCmd`。实例数已写入索引缓冲对象，不需要在 CPU 上为每个法师单独录一条绘制命令。 [InstanceDrawDemo.cpp · L273–290](InstanceDrawDemo.cpp#L273-L290)

## 动手验证

降低 Instance 后观察相邻模型，再打开 AutoSpin。逐步增加实例数，检查分布和旋转是否连续。

**对照实验**　将 Instance 降到 6，前六个实例应来自六个不同的起始方向。逐渐增加数量，外缘向外生长。减半数量后，理论最大半径约为原来的 0.707 倍。

**排查方法**　大量实例挤在一点时检查实例步幅和输入频率。位置正确但亮部不随实例旋转时，检查法线是否也使用了当前实例的旋转。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 33_InstanceDraw
.\build\examples\Release\33_InstanceDraw.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 33 --frames 12
```

## 关联文件

- [主程序](InstanceDrawDemo.cpp)
- [着色器 33_InstanceDraw](../assets/shaders/33_InstanceDraw/)
- [obj.vert](../assets/shaders/33_InstanceDraw/obj.vert)、[obj.frag](../assets/shaders/33_InstanceDraw/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 33 --frames 12 --capture
```

检查 `build/validation/33_InstanceDraw.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoSpin`（0、1）、`Instance`（1、20480）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 33 --exercise --frames 36 --logs build/validation/options
```
