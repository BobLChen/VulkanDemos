# 28 双四元数蒙皮

[全部示例](../README.md) · [上一例](../27_SkeletonPackIndexWeight/README.md) · [下一例](../29_SkinInTexture/README.md)

用实部与对偶部表示骨骼的刚体变换，比较两条顶点计算路径。

![28 · 双四元数蒙皮 · Windows](../../preview/28_SkeletonQuat.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![28 · 双四元数蒙皮 · Android](../../preview/28_SkeletonQuat_Android.png)

</details>

## 工作原理

双四元数用一对四元数表示刚体变换。实部表示旋转，对偶部编码与旋转相关的平移。混合前先让四个旋转落在同一半球，再按权重相加并归一化，可改善直接平均旋转矩阵造成的关节收缩。

## 实现步骤

### 1. 准备刚体变换

以网格局部骨骼编号找到最终矩阵，消去网格节点的全局变换后，提取旋转四元数与平移。这个表示针对旋转和平移，不能单独编码任意非均匀缩放。 [SkeletonQuatDemo.cpp · L112–124](SkeletonQuatDemo.cpp#L112-L124)

### 2. 构造对偶部

将平移当作实数分量为零的四元数，与旋转相乘再乘 0.5。每根骨骼写两个连续的四分量向量。用 8 个浮点数代替 4×4 矩阵的 16 个分量。 [SkeletonQuatDemo.cpp · L127–135](SkeletonQuatDemo.cpp#L127-L135)

### 3. 统一四元数符号

旋转 q 和 −q 表示相同姿态。以第一个实部作参考，点积为负就同时翻转另一根骨骼的实部和对偶部，避免相同姿态在加权时抵消。 [obj.vert · L114–126](../assets/shaders/28_SkeletonQuat/obj.vert#L114-L126)

### 4. 归一化混合结果

对两部分使用同一组权重。把整个双四元数除以混合实部的长度，分母设置下限。不能分别将两部分都归一化，否则平移尺度会改变。 [obj.vert · L128–132](../assets/shaders/28_SkeletonQuat/obj.vert#L128-L132)

```glsl
mat2x4 blendDualQuat = dualQuat0 * skinWeight.x;
blendDualQuat += dualQuat1 * skinWeight.y;
blendDualQuat += dualQuat2 * skinWeight.z;
blendDualQuat += dualQuat3 * skinWeight.w;
blendDualQuat /= max(length(blendDualQuat[0]), 1e-8);
```

### 5. 对照两条计算路径

关闭 Optimize 时先还原矩阵，开启时直接用双四元数变换。位置需要旋转并平移，法线仅应用旋转。两条分支使用同一份混合结果。 [obj.vert · L138–158](../assets/shaders/28_SkeletonQuat/obj.vert#L138-L158)

## 动手验证

暂停同一帧后切换 Optimize，再提高 Speed 观察手臂和腿部。模型不应突然翻转。

**对照实验**　设两根骨骼分别存 q 与 −q，权重各半。未修正符号时实部会变成零，修正后仍是 q。暂停到肘部弯曲的一帧，切换 Optimize 验证两条路径的轮廓。

**排查方法**　某几帧突然翻转时检查半球修正。若旋转正常、位置漂移，检查实部和对偶部是否一起取反，以及四元数乘法顺序是否一致。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 28_SkeletonQuat
.\build\examples\Release\28_SkeletonQuat.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 28 --frames 12
```

## 关联文件

- [主程序](SkeletonQuatDemo.cpp)
- [早期版本的操作动画](../../preview/28_SkeletonDualQuat.gif)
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
