# 95 捕获、导出和重建管线二进制

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/95_PipelineBinary/Main.comp)

捕获真实管线，将所有分片分别导出为键与数据，在同一设备重新导入并创建第二条管线。另用模块标识符尝试无编译查找，未命中时回到已导入管线。

![95_PipelineBinary · Windows · NVIDIA GeForce RTX 4080 · `Source`](../../preview/95_PipelineBinary.png)

Windows · NVIDIA GeForce RTX 4080 · `Source`

## 工作原理

管线二进制是一组由驱动返回的键和数据，着色器模块标识符则只标识模块。前者带有重建所需的二进制内容，后者只能用来尝试查找已有结果。本例先保证导出的数据能在同一设备重新导入，再测试只有标识符时的查找路径。

**设备准备**　`pipelineBinaries` 对应导出和导入二进制数据，`shaderModuleIdentifier` 对应只提供标识符的查找。比较两条路径各自传给管线创建函数的内容。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L65) → [准备资源](Demo.cpp#L67-L168) → [录制命令](Demo.cpp#L170-L181)

## 实现步骤

### 1. 保留源管线的捕获数据

在计算管线创建信息中连接带捕获标志的结构，提供原始模块与布局，创建 `m_Source`。这里单独管理导出数据，创建源管线时不传应用管线缓存。 [Demo.cpp · L77–87](Demo.cpp#L77-L87)

### 2. 枚举全部二进制对象

先用源管线查询分片数。分片数为零就停止。按返回值分配句柄数组，再调用一次取得全部对象。不能简单假设每条管线只对应一段字节。 [Demo.cpp · L88–116](Demo.cpp#L88-L116)

### 3. 保存每个分片的键与内容

第一次读取取得键和长度，调整对应字节数组的大小后再读取正文。每份数据独立保存在 `storage[i]` 中，这样后面的指针在导入时仍然有效。面板展示所有分片的总字节数。 [Demo.cpp · L121–132](Demo.cpp#L121-L132)

```cpp
for (uint32 i = 0; i < n; ++i)
{
    VkPipelineBinaryDataInfoKHR query{VK_STRUCTURE_TYPE_PIPELINE_BINARY_DATA_INFO_KHR};
    query.pipelineBinary = objects[i];
    auto& blob = blobs[i];
    MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, nullptr));
    storage[i].resize(blob.dataSize);
    blob.pData = storage[i].data();
    MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, blob.pData));
    m_Size += blob.dataSize;
    objects[i] = VK_NULL_HANDLE;
}
```

### 4. 释放捕获数据并重建

先释放源管线关联的捕获数据。随后把输入改为键与字节数组，重新创建二进制句柄，再通过 `VkPipelineBinaryInfoKHR` 连接到管线创建信息，得到独立的 `m_Imported` 对象。 [Demo.cpp · L133–146](Demo.cpp#L133-L146)

### 5. 用模块标识符探测

获取源模块的标识符并接到阶段信息上，清空模块句柄，启用遇到编译需求时快速返回的标志。如果驱动要求编译，则把 `m_Lookup` 留空，保留可用的导入管线。 [Demo.cpp · L148–167](Demo.cpp#L148-L167)

### 6. 核对实际选择

Source 选择原始对象，Imported 选择导入对象，第三档只有查找成功才使用新对象。最终检查要求二进制总长非零，且导入对象与原始对象的句柄不同。 [Demo.cpp · L170–186](Demo.cpp#L170-L186)

```cpp
virtual void Record(VkCommandBuffer cmd) override
{
    m_Pipeline = m_Mode == 0 ? m_Source : (m_Mode == 2 && m_Lookup ? m_Lookup : m_Imported);
    m_Stats = std::to_string(m_Size) + " bytes" + (m_Lookup ? " / ID hit" : " / ID miss, using binary");
    TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
    const Push params = Params();
    vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
    vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
}

virtual bool CheckResult() override
{
    return m_Size && m_Imported && m_Imported != m_Source;
}
```

## 动手验证

在左上角用 `Mode` 切换 `Source`、`Imported`、`Identifier lookup`。

暂停动画检查前两档画面是否相同。观察本机二进制大小以及标识符是否命中，数据不会写入磁盘。

本次 Windows 验证记录为 `9620 bytes / ID hit`。

**对照实验**　关闭动画后对比三个模式的亮点位置与颜色，再读面板的 ID hit 或 ID miss。第三档即使显示相同画面，也可能是因为查找失败后使用了导入结果。这里没有验证跨设备复用。

**排查方法**　重建失败时检查分片数、键与字节的配对、存储数组生命周期，以及创建阶段是否仍挂着捕获标志。查找失败时不要把模块标识符当作可执行的 SPIR-V。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 95_PipelineBinary
.\build\examples\Release\95_PipelineBinary.exe
python tools/validate_examples.py --only 95 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_pipeline_binary / shader module identifier`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 管线编译反馈、工具及私有数据](../94_PipelineFeedback/README.md) · [下一例 · 空描述符与逐管线鲁棒性](../96_RobustDescriptors/README.md)
