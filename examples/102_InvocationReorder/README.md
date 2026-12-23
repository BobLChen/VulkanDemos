# 102 光追命中对象与调用重排

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Reorder.rgen](../assets/shaders/102_InvocationReorder/Reorder.rgen) · [Nvidia.rgen](../assets/shaders/102_InvocationReorder/Nvidia.rgen)

把加速结构遍历与命中着色分开，按实例编号给出三位一致性提示，随后执行命中对象关联的着色器。是否执行硬件重排由驱动决定。

![102_InvocationReorder · Windows · NVIDIA GeForce RTX 4080 · `Trace`](../../preview/102_InvocationReorder.png)

Windows · NVIDIA GeForce RTX 4080 · `Trace`

<details>
<summary>查看 --predecessor 运行截图</summary>

![102_InvocationReorder · 早期接口 · Trace](../../preview/102_InvocationReorder_Predecessor.png)

早期接口 · Trace

构建本例后，在仓库根目录执行下列命令。单独指定输出目录，保留用于对照的默认路径截图。

```powershell
python tools/validate_examples.py --only 102 --predecessor --exercise --frames 7 --capture --logs build/validation/102-early
```

</details>

## 工作原理

同时出发的相邻射线可能命中完全不同的材质，使后续执行路线分散。命中对象允许先完成遍历，保留将要执行的命中或未命中工作，再向实现提供相似性提示。本例用实例编号模拟四类材质，并给未命中单独留一个编号，便于观察分组依据。

**设备准备**　对照 [101 号](../101_TracePipeline/README.md)的扩展列表，找出 `--predecessor` 切换的是哪一个扩展名。两条路径都会检查 `rayTracingInvocationReorder`，再使用各自的射线生成模块。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L30) → [查询和启用特性](Demo.cpp#L33-L87) → [准备资源](Demo.cpp#L89-L100) → [录制命令](Demo.cpp#L163-L172)

## 实现步骤

### 1. 选择扩展分支

先申请 101 号的公共光追能力，按 `--predecessor` 选择 NV 或 EXT 扩展。两条路径都要求调用重排功能。运行前先确认驱动提供所选扩展名。 [Demo.cpp · L10–30](Demo.cpp#L10-L30)

### 2. 只替换射线生成阶段

选择 `Reorder.rgen` 或 `Nvidia.rgen`，继续使用 101 号的天空与晶体着色器。面板显示设备给出的重排提示和接口名称，后续通过画面检查两条路径是否保持语义一致。 [Demo.cpp · L89–100](Demo.cpp#L89-L100)

### 3. 将遍历与着色分开

第一档直接执行传统的 `traceRayEXT`。其余档先建立空命中对象，再用相同的起点、方向、范围和可见掩码追踪。此时还没执行对应的材质着色器。 [Reorder.rgen · L27–35](../assets/shaders/102_InvocationReorder/Reorder.rgen#L27-L35)

### 4. 计算三位提示并执行

命中时取实例自定义编号模 4，得到 0 至 3。未命中指定为 4。五种情况需要三位才可区分。提供提示后，显式执行命中对象所指向的着色器，将结果写回原先的载荷。 [Reorder.rgen · L34–42](../assets/shaders/102_InvocationReorder/Reorder.rgen#L34-L42)

```glsl
hitObjectRecordEmptyEXT(event);
hitObjectTraceRayEXT(event, scene, gl_RayFlagsOpaqueEXT, 255, 0, 0, 0, eye, .001, dir, 90., 0);
uint bin = hitObjectIsHitEXT(event) ? uint(hitObjectGetInstanceCustomIndexEXT(event)) % 4u : 4u;
reorderThreadEXT(event, bin, 3);
hitObjectExecuteShaderEXT(event, 0);
if (pc.mode == 2 && bin != 4u)
{
    payload.rgb = .54 + .44 * cos(float(bin) * 1.6 + vec3(1., 3., 5.));
}
```

### 5. 验证旧接口的等价流程

对照 NV 版本中同样的遍历、分类、提示、执行四步。Material bins 档只为命中的物体覆盖底色，因此天空仍会沿用未命中结果。这里的分组可视化不能直接反映硬件最终调度次序。 [Nvidia.rgen · L34–44](../assets/shaders/102_InvocationReorder/Nvidia.rgen#L34-L44)

## 动手验证

在左上角用 `Mode` 切换 `Trace`、`Reorder`、`Material bins`。

追加 `--predecessor` 选择旧版 `VK_NV_ray_tracing_invocation_reorder` 接口。

比较传统跟踪与重排路径。最后一档展示用于重排的四类材质，面板只报告驱动提示，不推断加速比。

| 模式 | Windows 首轮记录 | 早期接口首轮记录 |
| --- | --- | --- |
| `Trace` | Driver hint / reorder / EXT | Driver hint / reorder / NV |
| `Reorder` | Driver hint / reorder / EXT | Driver hint / reorder / NV |
| `Material bins` | Driver hint / reorder / EXT | Driver hint / reorder / NV |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　先暂停检查 Trace 和 Reorder 的晶面是否一致，再选 Material bins 数颜色类型。额外运行 `python tools/validate_examples.py --predecessor --only 102 --exercise --frames 7 --capture`，对照两条接口的截图与日志。

**排查方法**　分组颜色正确但普通重排档全黑时，检查是否漏掉执行命中着色器的步骤，以及载荷位置是否仍为 0。若驱动提示不重排，仍应能得到语义正确的画面。要判断加速幅度需另测代表性负载。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 102_InvocationReorder
.\build\examples\Release\102_InvocationReorder.exe
python tools/validate_examples.py --only 102 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_ray_tracing_invocation_reorder`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 光追管线、着色器绑定表与位置获取](../101_TracePipeline/README.md) · [下一例 · 纹素缓冲区对齐和非语义调试信息](../103_TexelAlignment/README.md)
