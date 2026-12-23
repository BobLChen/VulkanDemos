# 108 子组内统一控制流与活跃线程

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/108_SubgroupFlow/Main.comp)

对每个子组先执行投票，所有成员根据统一的票数决定是否进入分支，在汇合点后继续着色。非空时才读取第一个活跃线程。

![108_SubgroupFlow · Windows · NVIDIA GeForce RTX 4080 · `Majority`](../../preview/108_SubgroupFlow.png)

Windows · NVIDIA GeForce RTX 4080 · `Majority`

<details>
<summary>查看 Android 真机截图</summary>

![108_SubgroupFlow · Android · Adreno 740 · Majority](../../preview/108_SubgroupFlow_Android.png)

Android · Adreno 740 · Majority

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 108 --exercise --frames 7 --logs build/validation/108-frame7
```

</details>

## 工作原理

每个像素先独立判断是否通过阈值。子组投票把这些分散的判断收集为同一份掩码，各通道据此得到相同的票数，因而可以一起决定是否进入后续分支。进入分支后仍允许每个像素选择自己的颜色。统一的分支条件与逐像素的结果可以同时存在。

**设备准备**　`shaderSubgroupUniformControlFlow` 对应着色器的子组一致控制流约定。找出投票产生的掩码，沿掩码追到所有通道共同作出的分支决定。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L17) → [查询和启用特性](Demo.cpp#L20-L39) → [准备资源](Demo.cpp#L41-L68) → [录制命令](Demo.cpp#L70-L79)

## 实现步骤

### 1. 确认可用的子组操作

开启子组统一控制流，另查 `supportedOperations` 中是否包含投票能力。着色器入口声明相应控制流属性。面板会报告设备子组宽度，可用于解释画面的分块形态。 [Demo.cpp · L41–68](Demo.cpp#L41-L68)

### 2. 为每个像素产生判断

将横向、纵向和径向波形相加，再用滑块控制阈值。`activePixel` 表示该像素是否满足图案条件，和执行到此处的 GPU 通道是否活跃是两个概念。 [Main.comp · L16–23](../assets/shaders/108_SubgroupFlow/Main.comp#L16-L23)

### 3. 建立两种计数

第一份投票掩码记录通过条件的调用数，第二次对常量 true 投票获得当前参与数。将两者相除就得到当前子组内通过的比例，无需假定设备一定有 32 条通道。 [Main.comp · L23–26](../assets/shaders/108_SubgroupFlow/Main.comp#L23-L26)

```glsl
bool activePixel = field > .5 - pc.value;
uvec4 ballot = subgroupBallot(activePixel);
uint votes = subgroupBallotBitCount(ballot);
uint size = subgroupBallotBitCount(subgroupBallot(true));
```

### 4. 安全地寻找首个通过者

只有掩码非空才调用 `subgroupBallotFindLSB`。最低置位的编号决定组内色调。Leaders 模式把该通道标成金色，其余像素变暗。空组保持背景。 [Main.comp · L28–44](../assets/shaders/108_SubgroupFlow/Main.comp#L28-L44)

```glsl
if (votes != 0u)
{
    uint first = subgroupBallotFindLSB(ballot);
    vec3 tint = .53 + .42 * cos(float(first) * .45 + vec3(0, 2, 4));
    if (activePixel)
    {
        rgb = tint;
    }
    if (pc.mode == 0)
    {
        rgb = mix(rgb, vec3(.25, .96, .83), float(votes) / float(size));
    }
    if (pc.mode == 2)
    {
        rgb = first == gl_SubgroupInvocationID ? vec3(1, .82, .35) : rgb * .23;
    }
}
```

### 5. 解释三档输出

Majority 依据票数比例连续混入青色，没有硬性的半数阈值。Active lanes 仅显示通过的像素。Leaders 突出每个非空子组的第一个通过者，最后才做图像范围检查。 [Main.comp · L32–47](../assets/shaders/108_SubgroupFlow/Main.comp#L32-L47)

## 动手验证

在左上角用 `Mode` 切换 `Majority`、`Active lanes`、`Leaders`。

第一档按票数着色，第二档仅保留活跃成员，第三档以黄色突出被选出的线程。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Majority` | 32 lanes / subgroup | 64 lanes / subgroup |
| `Active lanes` | 32 lanes / subgroup | 64 lanes / subgroup |
| `Leaders` | 32 lanes / subgroup | 64 lanes / subgroup |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停后逐步增加 `Amount`，观察通过区域扩大时 Leaders 的亮点是否移动。假定四个活跃调用只有编号 1、3 通过，则掩码低四位为 1010，比例为一半，首个通过者是编号 1。

**排查方法**　如果空白区域出现随机亮点，先检查零票保护。若亮点排列与另一台 GPU 不同，比较子组宽度及调用映射，不要把通道编号直接解释成固定屏幕列号。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 108_SubgroupFlow
.\build\examples\Release\108_SubgroupFlow.exe
python tools/validate_examples.py --only 108 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_shader_subgroup_uniform_control_flow`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 最小纹理层级与边框分量映射](../107_MinimumLod/README.md) · [下一例 · 高通图像滤波与实际图块尺寸](../109_BoxFilter/README.md)
