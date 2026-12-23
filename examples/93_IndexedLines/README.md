# 93 八位索引、实例分频与线段光栅化

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.vert](../assets/shaders/93_IndexedLines/Orbit.vert) · [Orbit.frag](../assets/shaders/93_IndexedLines/Orbit.frag)

用 129 字节的索引缓冲区画 128 条闭合曲线。颜色属性每四个实例更新一次，也可用零分频让所有实例共享第一个元素。桌面使用 maintenance5 指定有效索引区间。

![93_IndexedLines · Windows · NVIDIA GeForce RTX 4080 · `Bresenham`](../../preview/93_IndexedLines.png)

Windows · NVIDIA GeForce RTX 4080 · `Bresenham`

<details>
<summary>查看 Android 真机截图</summary>

![93_IndexedLines · Android · Adreno 740 · Bresenham](../../preview/93_IndexedLines_Android.png)

Android · Adreno 740 · Bresenham

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 93 --exercise --frames 7 --logs build/validation/93-frame7
```

</details>

## 工作原理

一条闭合曲线只需保存采样点编号，坐标由着色器解析计算。128 个不同编号能装进每项一个字节的索引缓冲。128 条曲线还可以每四条共用一份颜色，把颜色表缩成 32 项。索引决定沿曲线前进到哪里，实例分频则决定什么时候取下一种颜色。

**设备准备**　Android 在 Vulkan 1.3 上分别登记线光栅化、8 位索引和顶点属性除数扩展。Windows 从 1.4 核心结构请求对应功能。可以先用 `indexTypeUint8` 对照两条路径。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L23) → [查询和启用特性](Demo.cpp#L26-L130) → [准备资源](Demo.cpp#L132-L177) → [录制命令](Demo.cpp#L179-L211)

## 实现步骤

### 1. 检查平台能力

Android 从线光栅化、八位索引和实例属性分频三个扩展取得功能。Windows 使用 Vulkan 1.4 对应特性，并启用 maintenance5 来指定索引绑定的有效长度。零分频还需单独检查。 [Demo.cpp · L26–130](Demo.cpp#L26-L130)

### 2. 准备闭合路径

令第 `i` 个索引等于 `i % 128`。前 128 项覆盖一周，最后一项回到 0。线带拓扑依次连接相邻索引。另建 32 项浮点色调表，作为按实例读取的顶点属性。 [Demo.cpp · L132–152](Demo.cpp#L132-L152)

### 3. 构建三套光栅配置

前两档分频均为 4，实例 0 至 3 读第 0 项，4 至 7 读第 1 项，以此类推。它们的差异是 Bresenham 与矩形线段的覆盖规则。第三档保持矩形模式并改成零分频，全部实例取第一个色调。 [Demo.cpp · L164–176](Demo.cpp#L164-L176)

```cpp
for (int i = 0; i < 3; ++i)
{
    frequency.divisor = i == 2 ? 0 : 4;
    line.lineRasterizationMode =
        i == 0 ? VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT : VK_LINE_RASTERIZATION_MODE_RECTANGULAR_EXT;

    pipelineState.stages[0].module = Module("93_IndexedLines/Orbit.vert", VK_SHADER_STAGE_VERTEX_BIT);
    pipelineState.stages[1].module = Module("93_IndexedLines/Orbit.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
    pipelineState.pipeline.layout = m_Layout;
    MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr,
        &m_Pipelines[i]));
    Own(m_Pipelines[i]);
}
```

### 4. 提交绘制

先绑定颜色流，再按平台选择八位索引绑定接口。`vkCmdDrawIndexed` 的 129 是每条曲线的索引数，128 是曲线的实例数。两者恰好接近，含义却不能交换。 [Demo.cpp · L200–208](Demo.cpp#L200-L208)

### 5. 从两个编号重建曲线

顶点编号决定极角，实例编号影响半径与横向摆动。`tone` 只影响输出颜色，因此共享颜色时仍能看到完整的 128 条曲线。 [Orbit.vert · L16–22](../assets/shaders/93_IndexedLines/Orbit.vert#L16-L22)

```glsl
float t = float(gl_InstanceIndex) / 128.;
float a = float(gl_VertexIndex) * 6.283185 / 128.;
float r = .09 + .34 * t + .097 * pc.value * cos(a * 6. + t * 8. - pc.time);
vec2 p = vec2(cos(a), sin(a)) * r;
p.x += .19 * sin(t * 6. + pc.time * .6);
gl_Position = vec4(p * 2. / vec2(pc.aspect, 1.), 0, 1);
paint = .57 + .42 * cos(tone * 5.4 + vec3(2.3, 1.1, .18));
```

## 动手验证

在左上角用 `Mode` 切换 `Bresenham`、`Rectangle`、`Shared tint`。

比较 Bresenham 和矩形规则在曲线边缘的像素覆盖。Shared tint 中所有颜色一致。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Bresenham` | Divisor 4 / 32 tints |
| `Rectangle` | Divisor 4 / 32 tints |
| `Shared tint` | Divisor 0 / shared |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停后先在前两档放大观察斜率较大的线段边缘。再选 Shared tint，颜色应归一而轮廓保持分离。手算最后一个实例的颜色索引为 127 整除 4，结果是 31。

**排查方法**　尾端缺一段时先检查最后的 0 是否包含在绘制范围内。颜色表越界时检查分频结构是否接到了顶点输入状态，以及绑定的输入速率是否为实例级。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 93_IndexedLines
.\build\examples\Release\93_IndexedLines.exe
python tools/validate_examples.py --only 93 --exercise --frames 7 --capture
```

主要接口为 `Line rasterization / divisor / indexTypeUint8`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 片元降级与终止](../92_HelperInvocations/README.md) · [下一例 · 管线编译反馈、工具及私有数据](../94_PipelineFeedback/README.md)
