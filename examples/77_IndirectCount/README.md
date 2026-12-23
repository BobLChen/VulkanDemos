# 77 GPU 剔除与间接绘制计数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.glsl](../assets/shaders/77_IndirectCount/Orbit.glsl) · [Cull.comp](../assets/shaders/77_IndirectCount/Cull.comp) · [Flock.vert](../assets/shaders/77_IndirectCount/Flock.vert) · [Flock.frag](../assets/shaders/77_IndirectCount/Flock.frag)

计算阶段并行测试 4096 个轨道实例，原子压紧 VkDrawIndirectCommand 数组。前四字节是 GPU 写出的绘制数量，图形阶段直接消费，绘制前无需 CPU 回读。

![77_IndirectCount · Windows · NVIDIA GeForce RTX 4080 · `Orbit`](../../preview/77_IndirectCount.png)

Windows · NVIDIA GeForce RTX 4080 · `Orbit`

<details>
<summary>查看 Android 真机截图</summary>

![77_IndirectCount · Android · Adreno 740 · Orbit](../../preview/77_IndirectCount_Android.png)

Android · Adreno 740 · Orbit

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 77 --exercise --frames 7 --logs build/validation/77-frame7
```

</details>

## 工作原理

GPU 剔除有两个输出。一个是紧密排列的绘制参数，另一个是这帧应该执行多少条命令。计算着色器用原子递增分配输出位置，图形命令直接从缓冲读取计数。CPU 只在呈现后读取统计值，绘制不依赖 CPU 先把可见数量取回来。

**设备准备**　`drawIndirectCount` 让 GPU 提供绘制条数。还要核对基础特性 `multiDrawIndirect` 和 `drawIndirectFirstInstance`，因为同一次调用可以执行多条命令，每条都保留自己的起始实例。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L16) → [查询和启用特性](Demo.cpp#L19-L61) → [准备资源](Demo.cpp#L65-L92) → [录制命令](Demo.cpp#L94-L98)

## 实现步骤

### 1. 划分命令缓冲的数据区

第一个 `uint` 放计数，后面的 `uvec4` 数组按 16 字节对齐，所以第一条命令从字节 16 开始。每条命令四个 32 位字段，4096 条加头部共 65552 字节。用途同时包含存储、间接读取与传输目标。 [Demo.cpp · L65–90](Demo.cpp#L65-L90)

### 2. 先清零再分派

只清前 16 字节。旧命令即便还在，只要不落在新计数范围内就不会执行。屏障使传输写入对后面的计算读写可见，再启动 64 组，每组 64 个调用。 [Demo.cpp · L100–119](Demo.cpp#L100-L119)

### 3. 压紧幸存项

每个调用用原始编号计算轨道位置。三档分别按半径、角向开口、水平阈值判断。`atomicAdd` 返回加一前的值，正好是唯一空槽。写入的四项依次是顶点数 3、实例数 1、首顶点 0、首实例编号。 [Cull.comp · L14–29](../assets/shaders/77_IndirectCount/Cull.comp#L14-L29)

```glsl
uint id = gl_GlobalInvocationID.x;
vec2 p = positionOf(id);
bool keep = length(p) < .25 + .52 * pc.value;
if (pc.mode == 1)
{
    keep = cos(7. * atan(p.y, p.x) + pc.time) > pc.value * 1.6 - .8;
}
if (pc.mode == 2)
{
    keep = p.x < pc.value * 1.35 - .68;
}
if (keep)
{
    uint slot = atomicAdd(count, 1u);
    draws[slot] = uvec4(3, 1, 0, id);
}
```

### 4. 由命令处理器消费结果

把计算写入同步到间接命令读取及主机读取。随后 [DrawVisibleInstances](Demo.cpp#L150-L156) 中的 `vkCmdDrawIndirectCount` 两次引用同一个缓冲，偏移分别为 16 和 0。上限为 4096，步幅使用 `sizeof(VkDrawIndirectCommand)`。 [Demo.cpp · L121–129](Demo.cpp#L121-L129)

```cpp
VkMemoryBarrier2 generatedDraws = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
generatedDraws.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
generatedDraws.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
generatedDraws.dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_HOST_BIT;
generatedDraws.dstAccessMask = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT;
VkDependencyInfo indirectRead = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
indirectRead.memoryBarrierCount = 1;
indirectRead.pMemoryBarriers = &generatedDraws;
vkCmdPipelineBarrier2(cmd, &indirectRead);
```

### 5. 找回原始实例位置

压紧后的命令序号和原始实例号可能不同。顶点位置按 `gl_InstanceIndex` 查询共享轨道公式，亮度则按 `gl_DrawID` 调制。原子操作取得槽位的顺序不保证每次相同。 [Flock.vert · L9–16](../assets/shaders/77_IndirectCount/Flock.vert#L9-L16)

### 6. 验证剔除真的发生

呈现完成后查看映射区首个整数。默认验证条件要求至少一条命令可见且没有全部放行。该条件用于当前默认参数，手动把剔除阈值推到极端时需要结合场景判断。 [Demo.cpp · L159–168](Demo.cpp#L159-L168)

## 动手验证

在左上角用 `Mode` 切换 `Orbit`、`Radial gate`、`Wipe`。

在圆形、扇形和扫掠裁剪间切换。左上角显示上一帧实际绘制数量。测试在提交栅栏完成后回读计数，检查剔除是否发生。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Orbit` | 3145 / 4096 draws | 3145 / 4096 draws |
| `Radial gate` | 1736 / 4096 draws | 1737 / 4096 draws |
| `Wipe` | 2628 / 4096 draws | 2628 / 4096 draws |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　选择 Wipe 并暂停动画，缓慢增加 `Amount`。阈值向右移动，应有越来越多的三角形通过。再改为 Radial gate，同样增大参数会收窄保留的角度范围，绘制数反而减少。

**重复验证**　对照同一帧的可见数量和覆盖范围。`Cull.comp` 通过 `atomicAdd` 领取命令位置，重叠三角形的绘制顺序可能变化，整幅图的 RGB 总和也可能略有差异。

**排查方法**　数量每帧增加且不回落时，先检查计数清零及传输到计算的屏障。数量正确而三角形挤在一起时，核对命令偏移、步幅和第四字段。计算与顶点阶段必须使用同一个 [轨道函数](../assets/shaders/77_IndirectCount/Orbit.glsl)。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 77_IndirectCount
.\build\examples\Release\77_IndirectCount.exe
python tools/validate_examples.py --only 77 --exercise --frames 7 --capture
```

主要接口为 `vkCmdDrawIndirectCount`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 可变长度描述符数组与非一致索引](../76_BindlessMaterials/README.md) · [下一例 · 动态顶点输入与光栅状态](../78_DynamicVertex/README.md)
