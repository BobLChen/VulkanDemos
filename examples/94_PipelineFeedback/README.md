# 94 管线编译反馈、工具及私有数据

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/94_PipelineFeedback/Main.comp)

查询图形工具，记录两次管线创建的有效耗时。第二次若驱动要求编译，就去掉快速失败标志再创建。把读回的私有数据标签送入着色器。

![94_PipelineFeedback · Windows · NVIDIA GeForce RTX 4080 · `Original`](../../preview/94_PipelineFeedback.png)

Windows · NVIDIA GeForce RTX 4080 · `Original`

<details>
<summary>查看 Android 真机截图</summary>

![94_PipelineFeedback · Android · Adreno 740 · Original](../../preview/94_PipelineFeedback_Android.png)

Android · Adreno 740 · Original

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 94 --exercise --frames 7 --logs build/validation/94-frame7
```

</details>

## 工作原理

两次创建内容相同的计算管线，可分别观察创建反馈与是否需要重新编译。另给两个管线对象写入不同的私有数据标签。绘制时把读回的标签送入着色器，让颜色告诉你当前绑定了哪一个对象。创建耗时、是否要求编译和对象身份是三项独立观测。

**设备准备**　`pipelineCreationCacheControl` 用于控制遇到编译需求时怎样返回，`privateData` 用于给管线对象写标签。计时结果还要单独检查反馈是否有效。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L40) → [准备资源](Demo.cpp#L42-L93) → [录制命令](Demo.cpp#L111-L124)

## 实现步骤

### 1. 枚举工具并分配标签槽

工具查询先获取数量，再填充带正确结构类型的数组。面板只显示第一个工具。私有数据槽用来按对象保存一个整数，同一槽可以给两个管线分别赋值。 [Demo.cpp · L52–67](Demo.cpp#L52-L67)

### 2. 准备两次创建

两次共用着色器模块、布局和管线缓存，为每次创建提供单独的反馈位置。第一次正常创建，第二次设置遇到编译需求就快速返回的标志。 [Demo.cpp · L70–81](Demo.cpp#L70-L81)

### 3. 处理需要编译的返回值

如果得到 `VK_PIPELINE_COMPILE_REQUIRED`，记录发生了重试，清掉该标志后重新创建。只有成功取得有效句柄才将它加入资源管理。不能用一次快速返回的结果直接作为管线。 [Demo.cpp · L77–92](Demo.cpp#L77-L92)

```cpp
for (int i = 0; i < 2; ++i)
{
    timing.pPipelineCreationFeedback = &m_Feedback[i];
    info.flags = i ? VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT : 0;
    VkResult r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &m_Passes[i]);
    if (r == VK_PIPELINE_COMPILE_REQUIRED)
    {
        m_Retry = true;
        info.flags = 0;
        r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &m_Passes[i]);
    }
    MODERN_CHECK(r);
    Own(m_Passes[i]);
    MODERN_CHECK(MODERN_DEVICE(vkSetPrivateData)(m_Device, VK_OBJECT_TYPE_PIPELINE, uint64_t(m_Passes[i]),
        m_Slot, uint64_t(i + 1)));
}
```

### 4. 记录身份并解释耗时

给两个对象分别设置 1 和 2。只有反馈带有效位时才显示耗时，纳秒除以 1000 转为微秒。缺少有效位应显示不可用，不能按零微秒处理。 [Demo.cpp · L90–107](Demo.cpp#L90-L107)

### 5. 从当前对象读回标签

前两档固定选择对象，第三档按时间交替。`vkGetPrivateData` 取得的值写入推送常量，最终检查还会按对象句柄确认标签是否对应。 [Demo.cpp · L113–128](Demo.cpp#L113-L128)

### 6. 将标签映射为颜色

由坐标和时间计算柱形的高度，再根据 `pc.data.x` 是否小于 1.5 选择青色或橙色。两条管线使用同一个着色器，颜色差异来自标签。 [Main.comp · L20–27](../assets/shaders/94_PipelineFeedback/Main.comp#L20-L27)

## 动手验证

在左上角用 `Mode` 切换 `Original`、`Cache probe`、`Tagged pipelines`。

交替模式的两种颜色由管线标签决定。比较驱动反馈的耗时，面板明确标出是否发生重新编译。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Original` | Tag 1 / compile not required |
| `Cache probe` | Tag 2 / compile not required |
| `Tagged pipelines` | Tag 1 / compile not required |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停比较前两档的柱形和颜色。再恢复动画，观察标签与颜色是否同步切换。记录第二次创建是否触发重试，不要仅根据耗时更短就认定发生了缓存命中。

**排查方法**　标签总为零时核对对象类型、句柄和私有数据槽是否一致。时间缺失时优先检查反馈有效位。准备比较编译开销时还要区分首次创建、重试和已有缓存的情况。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 94_PipelineFeedback
.\build\examples\Release\94_PipelineFeedback.exe
python tools/validate_examples.py --only 94 --exercise --frames 7 --capture
```

主要接口为 `pipelineCreationFeedback / privateData / toolingInfo`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 八位索引、实例分频与线段光栅化](../93_IndexedLines/README.md) · [下一例 · 捕获、导出和重建管线二进制](../95_PipelineBinary/README.md)
