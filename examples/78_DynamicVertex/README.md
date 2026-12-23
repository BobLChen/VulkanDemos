# 78 动态顶点输入与光栅状态

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Panel.vert](../assets/shaders/78_DynamicVertex/Panel.vert) · [Panel.frag](../assets/shaders/78_DynamicVertex/Panel.frag)

用一个管线在交错和分离顶点流之间切换。三角形列表中以 0xffff 重启，末顶点提供平面着色值，反向索引配合动态正面定义。

![78_DynamicVertex · Windows · NVIDIA GeForce RTX 4080 · `Interleaved`](../../preview/78_DynamicVertex.png)

Windows · NVIDIA GeForce RTX 4080 · `Interleaved`

<details>
<summary>查看 Android 真机截图</summary>

![78_DynamicVertex · Android · Adreno 740 · Interleaved](../../preview/78_DynamicVertex_Android.png)

Android · Adreno 740 · Interleaved

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 78 --exercise --frames 7 --logs build/validation/78-frame7
```

</details>

## 工作原理

顶点输入可以拆成两层。着色器始终在位置 0 读取二维坐标，在位置 1 读取色调。实际数据来自哪条绑定、相邻顶点隔多少字节则由绘制前的动态状态决定。再改变索引绕序与激发顶点，就能单独观察几何正反面和平面颜色的来源。

**设备准备**　把三项改动分开看。`vertexInputDynamicState` 决定怎样读顶点，`provokingVertexLast` 决定平坦插值取哪个顶点，`primitiveTopologyListRestart` 决定列表图元能否用重启索引分段。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L19) → [查询和启用特性](Demo.cpp#L22-L67) → [准备资源](Demo.cpp#L69-L97) → [录制命令](Demo.cpp#L99-L143)

## 实现步骤

### 1. 准备两种字节排列

交错布局每个顶点连续放 x、y 和色调，共 12 字节。分离布局先放四组二维坐标，共 32 字节，再放四个色调。索引缓冲预备了正反两套三角形，每套用 `0xffff` 隔开两组索引。 [Demo.cpp · L72–77](Demo.cpp#L72-L77)

### 2. 创建共同管线

把顶点输入、剔除、正面、图元拓扑和重启开关列入动态状态。光栅化结构另选末顶点提供平面属性。列表图元使用重启标记还要开启对应扩展功能。 [Demo.cpp · L78–97](Demo.cpp#L78-L97)

### 3. 描述取数规则

第 0 条绑定的步幅从 12 切成 8，色调从绑定 0 的偏移 8 改为绑定 1 的偏移 0。第二条流本身从同一缓冲的字节 32 开始，所以这里不能再给属性加一次 32。 [Demo.cpp · L117–128](Demo.cpp#L117-L128)

```cpp
const bool planar = m_Mode == 1;
VkVertexInputBindingDescription2EXT bindings[2] = {
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 0, planar ? 8u : 12u,
        VK_VERTEX_INPUT_RATE_VERTEX, 1},
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 1, 4, VK_VERTEX_INPUT_RATE_VERTEX,
        1}};
VkVertexInputAttributeDescription2EXT attr[2] = {
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
    {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 1, planar ? 1u : 0u,
        VK_FORMAT_R32_SFLOAT, planar ? 0u : 8u}};
VkBuffer streams[] = {planar ? m_Separate->buffer : m_Packed->buffer, m_Separate->buffer};
VkDeviceSize offsets[] = {0, 32};
```

### 4. 设置当前的解释方式

通过 `vkCmdSetVertexInputEXT` 发出绑定及属性描述，绑定实际顶点缓冲。开启背面剔除和三角形列表重启。反向模式同时把正面定义从顺时针切换到逆时针。 [Demo.cpp · L129–137](Demo.cpp#L129-L137)

### 5. 选择索引段

一次绘制使用七个索引和 96 个实例。第三档从第 8 个索引而非第 8 个字节开始。在重启标记两边各形成一个三角形。 [Demo.cpp · L138–141](Demo.cpp#L138-L141)

### 6. 读出末顶点的影响

实例编号生成 12 列、8 行面板。`tone` 参与颜色计算，`flat` 输出让三角形内部共用一个顶点的颜色。换绕序时末顶点可能改变，因此可以同时看到几何和颜色两方面的变化。 [Panel.vert · L18–23](../assets/shaders/78_DynamicVertex/Panel.vert#L18-L23)

## 动手验证

在左上角用 `Mode` 切换 `Interleaved`、`Planar`、`Opposite winding`。

切到 Planar 后方片变为菱形。观察反向绕序时每个三角形取色的变化。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Interleaved` | 1 stream / 1 pipeline |
| `Planar` | 2 streams / 1 pipeline |
| `Opposite winding` | 1 stream / 1 pipeline |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停后在 Interleaved 和 Planar 之间切换，观察流数量和三角形轮廓。再切换反向绕序，确认背面剔除开启时面板仍可见，注意对角线两侧的颜色。

**排查方法**　如果分离布局读到异常颜色，按“绑定起点 + 顶点序号 × 步幅 + 属性偏移”复算地址。若只有第三档消失，则优先核对正面定义是否跟随反向索引切换。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 78_DynamicVertex
.\build\examples\Release\78_DynamicVertex.exe
python tools/validate_examples.py --only 78 --exercise --frames 7 --capture
```

主要接口为 `vkCmdSetVertexInputEXT / extended dynamic state 1 + 2`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · GPU 剔除与间接绘制计数](../77_IndirectCount/README.md) · [下一例 · 任务着色器与网格簇剔除](../79_MeshShading/README.md)
