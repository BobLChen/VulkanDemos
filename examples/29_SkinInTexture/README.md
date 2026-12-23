# 29 将骨骼动画烘焙为纹理

[全部示例](../README.md) · [上一例](../28_SkeletonQuat/README.md) · [下一例](../30_SkinInstance/README.md)

用纹理保存不同时间的骨骼姿态，让顶点着色器按帧读取。

![29 · 将骨骼动画烘焙为纹理 · Windows](../../preview/29_SkinInTexture.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![29 · 将骨骼动画烘焙为纹理 · Android](../../preview/29_SkinInTexture_Android.png)

</details>

## 工作原理

动画可以在加载时预先求值。把每个采样时刻的所有骨骼排成一行连续数据，再映射到二维浮点纹理。运行时只需要确定起始地址，由顶点着色器按局部骨骼编号取回两条向量。

## 实现步骤

### 1. 合并关键时刻

把每个动画通道的平移、旋转和缩放时间合并，包含起点 0，排序后去重。每根骨骼占两个纹素，按宽度 64 向上取整算高度，并核对设备限制。 [SkinAnimation.h · L15–37](../common/SkinAnimation.h#L15-L37)

### 2. 烘焙双四元数

逐个时间调用 `GotoAnimation`，收集骨骼相对网格节点的变换。每个骨骼的八个浮点数连续写入，上传为四通道 32 位浮点纹理，保留负号和精度。 [SkinAnimation.h · L42–86](../common/SkinAnimation.h#L42-L86)

### 3. 选择帧首地址

用 `lower_bound` 查找首个不早于当前时间的关键时刻，越过末尾时取最后一项。当前帧的纹素偏移是 `帧号 × 骨骼数 × 2`。这里按关键帧取样，没有对相邻帧做线性混合。 [SkinInTextureDemo.cpp · L93–105](SkinInTextureDemo.cpp#L93-L105)

### 4. 从一维地址读取

从起始位置再加 `2 × 骨骼编号`。用地址对宽度取余得到 X，整数除法得到 Y。两次 `texelFetch` 精确读取实部和对偶部，避免过滤器混合不同骨骼。 [obj.vert · L99–109](../assets/shaders/29_SkinInTexture/obj.vert#L99-L109)

```glsl
mat2x4 ReadBoneAnim(int boneIndex, int startIndex)
{
    // 计算出当前帧动画的骨骼的索引
    int index = startIndex + boneIndex * 2;
    int width = textureSize(animMap, 0).x;
    mat2x4 animData;
    animData[0] = texelFetch(animMap, ivec2(index % width, index / width), 0);
    ++index;
    animData[1] = texelFetch(animMap, ivec2(index % width, index / width), 0);
    return animData;
}
```

### 5. 区分有无骨骼的网格

有骨骼时拆出权重、混合双四元数，再分别变换位置和法线。没有骨骼的部件使用原顶点。对应的开关由 CPU 在逐网格提交参数时填写。 [obj.vert · L142–160](../assets/shaders/29_SkinInTexture/obj.vert#L142-L160)

## 动手验证

暂停 AutoPlay，拖动 Time 到动作前段和末段。观察循环接缝以及手脚的运动方向。

**对照实验**　假设每帧有 20 根骨骼，第 2 帧第 3 根骨骼从地址 86 开始。宽度 64 时应读 (22, 1) 和 (23, 1)。选另一个跨行的帧首地址再验算一次。

**排查方法**　错误恰好每 64 个纹素重复时，核对取余与整数除法是否对调。动作轻微跳动时，先查看合并后的关键时间间隔，再检查是否需要相邻姿态插值。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 29_SkinInTexture
.\build\examples\Release\29_SkinInTexture.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 29 --frames 12
```

## 关联文件

- [主程序](SkinInTextureDemo.cpp)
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
