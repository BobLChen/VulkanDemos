# 71 子组与硬件执行单元可视化

[全部示例](../README.md) · [上一例](../70_SDFFont/README.md) · [下一例](../72_MeshLOD/README.md)

把片元执行时的子组调用号、Warp 和 SM 编号映射到屏幕颜色。

![71 · 子组与硬件执行单元可视化 · Windows](../../preview/71_ShuffleIntrinsics.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![71 · 子组与硬件执行单元可视化 · Android](../../preview/71_ShuffleIntrinsics_Android.png)

[移动端着色器](../../Android/app/src/main/shaders/71_ShuffleIntrinsics/shuffle.frag) 展示子组通道编号、奇偶性和分组。

</details>

## 工作原理

一个子组里的片元调用可以读到自己在组内的编号，也可以共享首个活动调用的信息。屏幕图案记录了硬件如何组织这些调用。桌面还可以观察 NVIDIA 的 Warp 和 SM 编号，移动端改用可用的子组信息。

## 实现步骤

### 1. 先确认当前平台

两个平台共用五档菜单。第 0 档是 UV 参照，第 1 档是子组调用号，第 4 档标出一个活动调用。中间两档的含义取决于编译平台，先核对菜单名称。 [ShuffleIntrinsicsDemo.cpp · L97–114](ShuffleIntrinsicsDemo.cpp#L97-L114)

### 2. 归一化硬件编号

组内编号除以组大小减一，Warp 和 SM 分别用各自编号范围归一化。分母最少取 1，避免只有一个编号时除零。之后统一用深蓝、青、橙三个色段表达数值。 [shuffle.frag · L32–45](../assets/shaders/71_ShuffleIntrinsics/shuffle.frag#L32-L45)

### 3. 标记首个活动调用

桌面端通过 `readFirstInvocationARB` 广播首个活动调用的编号。当前编号与它相同才画成黄色。处在边缘的子组可能有不活动的调用，因此不能直接判断编号是否为 0。 [shuffle.frag · L47–57](../assets/shaders/71_ShuffleIntrinsics/shuffle.frag#L47-L57)

```glsl
else if (type == 4)
{
    uint firstLaneId = readFirstInvocationARB(gl_SubGroupInvocationARB);

    if (firstLaneId == gl_SubGroupInvocationARB)
    {
        outFragColor = vec4(1, 1, 0, 1);
    }
    else
    {
        outFragColor = vec4(inUV0.x, inUV0.y, 0, 1);
```

### 4. 阅读色标

调用号模式在画面底部为每个编号画一格，按归一化值显示相应颜色。色标由 UV 构成，是读数参照，上方区域才是逐片元测得的实际结果。 [shuffle.frag · L62–68](../assets/shaders/71_ShuffleIntrinsics/shuffle.frag#L62-L68)

### 5. 分辨手机上的可观测量

Android 读取 `gl_SubgroupInvocationID` 和实际子组大小。中间两档按奇偶和每四个通道分组，最后一档用 `subgroupElect` 选出活动调用。它们无法用来推断 NVIDIA 的 SM 编号。 [shuffle.frag · L16–28](../../Android/app/src/main/shaders/71_ShuffleIntrinsics/shuffle.frag#L16-L28)

## 动手验证

先选 SubGroupInvocation 或 Lane ID，按底部色标辨认上方的像素图案。再选 FirstInvocation 或 First invocation，在原始尺寸下找出黄色标记。缩略图会混合相邻颜色。

**对照实验**　假设子组大小为 32，编号 0 与 31 对应色标两端，编号 15 对应约 0.484。数一数实际截图的色块，再用设备的子组大小验证。不同设备的排列不必相同。

**排查方法**　若截图缩小后看起来是一块纯色，先恢复到一比一再判断。切换 WarpID 或 SMID 后图案每帧不同可能来自动态调度，不能把编号视为固定屏幕坐标。

## 构建与运行

设备扩展见源码中的 `VK_EXT_SHADER_SUBGROUP_BALLOT_EXTENSION_NAME`、`VK_EXT_SHADER_SUBGROUP_VOTE_EXTENSION_NAME`、`VK_NV_SHADER_SM_BUILTINS_EXTENSION_NAME`。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 71_ShuffleIntrinsics
.\build\examples\Release\71_ShuffleIntrinsics.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 71 --frames 12
```

## 关联文件

- [主程序](ShuffleIntrinsicsDemo.cpp)
- [早期版本的操作动画](../../preview/71_ShuffleIntrinsics.gif)
- [着色器 71_ShuffleIntrinsics](../assets/shaders/71_ShuffleIntrinsics/)
- [shuffle.vert](../assets/shaders/71_ShuffleIntrinsics/shuffle.vert)、[shuffle.frag](../assets/shaders/71_ShuffleIntrinsics/shuffle.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 71 --frames 12 --capture
```

检查 `build/validation/71_ShuffleIntrinsics.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Type`（0 至 4）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 71 --exercise --frames 36 --logs build/validation/options
```
