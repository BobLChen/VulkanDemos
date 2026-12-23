# 26 矩阵骨骼蒙皮

[全部示例](../README.md) · [上一例](../25_Bloom/README.md) · [下一例](../27_SkeletonPackIndexWeight/README.md)

用逐骨骼的四阶矩阵变换角色顶点，建立后续压缩示例的参考画面。

![26 · 矩阵骨骼蒙皮 · Windows](../../preview/26_SkeletonMatrix4x4.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![26 · 矩阵骨骼蒙皮 · Android](../../preview/26_SkeletonMatrix4x4_Android.png)

</details>

## 工作原理

蒙皮让同一批顶点跟着骨架运动。每个顶点记录至多四个骨骼编号和权重。先求出骨骼从绑定姿态到当前姿态的变换，再把它们按权重混合。肩、肘等关节处多个骨骼共同作用，因此即使网格数量不变，轮廓也能连续变形。

## 实现步骤

### 1. 载入骨架属性

除位置、UV、法线外，要求模型提供四个索引和四个权重。加载结束后选择第 0 个动作。编号指向网格自己的骨骼表，后面会映射到模型骨架。 [SkeletonMatrix4x4Demo.cpp · L193–212](SkeletonMatrix4x4Demo.cpp#L193-L212)

### 2. 确定采样时间

自动播放时让模型根据时间步推进动画。暂停时改用 `GotoAnimation` 在指定时刻计算姿态，便于比较不同实现的同一帧。 [SkeletonMatrix4x4Demo.cpp · L138–148](SkeletonMatrix4x4Demo.cpp#L138-L148)

### 3. 整理骨骼矩阵

按网格骨骼表找到模型中的骨骼，再将最终变换接上网格节点全局矩阵的逆。后面还会应用模型矩阵，提前转换空间可以避免重复变换。该块最多容纳 64 个骨骼。 [SkeletonMatrix4x4Demo.cpp · L110–128](SkeletonMatrix4x4Demo.cpp#L110-L128)

### 4. 混合四个影响

以索引查矩阵，逐项乘上对应权重并累加。把混合结果接到模型矩阵之后。权重和为 1 时，所有骨骼都为单位变换的模型会保留原姿态。 [obj.vert · L35–41](../assets/shaders/26_SkeletonMatrix4x4/obj.vert#L35-L41)

```glsl
mat4 boneMatrix = bonesData.bones[int(inSkinIndex.x)] * inSkinWeight.x;
boneMatrix += bonesData.bones[int(inSkinIndex.y)] * inSkinWeight.y;
boneMatrix += bonesData.bones[int(inSkinIndex.z)] * inSkinWeight.z;
boneMatrix += bonesData.bones[int(inSkinIndex.w)] * inSkinWeight.w;

mat4 modeMatrix   = uboMVP.modelMatrix * boneMatrix;
mat3 normalMatrix = transpose(inverse(mat3(modeMatrix)));
```

### 5. 分别处理位置与法线

位置需要旋转和平移，经观察、投影变换进入裁剪空间。法线使用组合矩阵线性部分的逆转置并重新归一化，防止关节处的明暗随向量长度漂移。 [obj.vert · L41–49](../assets/shaders/26_SkeletonMatrix4x4/obj.vert#L41-L49)

## 动手验证

当前模型只有第 0 个动作。暂停 AutoPlay 后拖动 Time。观察肩、肘和膝盖附近的形变。

**对照实验**　假设顶点只受两个平移骨骼影响，X 平移分别为 0 和 8，权重分别为 0.75 和 0.25。预计它沿 X 移动 2。用这组数检查索引与权重的配对顺序。

**排查方法**　整个部件有固定偏移时，核对网格节点逆矩阵是否参与。少量顶点向远处拉长时，查看对应骨骼编号是否落在有效表内，再检查权重和。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 26_SkeletonMatrix4x4
.\build\examples\Release\26_SkeletonMatrix4x4.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 26 --frames 12
```

## 关联文件

- [主程序](SkeletonMatrix4x4Demo.cpp)
- [早期版本的操作动画](../../preview/26_Skeleton.gif)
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
