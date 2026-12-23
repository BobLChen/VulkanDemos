# 122 可变描述符、运行时常量数组与64位索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Uniform.comp](../assets/shaders/122_MutableDescriptors/Uniform.comp) · [Storage.comp](../assets/shaders/122_MutableDescriptors/Storage.comp)

把一个可变槽位限制为常量缓冲和存储缓冲两种类型。池为一个集合预留空间并允许超额分配，再实际申请两个集合。读取颜色时分别使用运行时长度常量数组和64位存储索引。

![122_MutableDescriptors · Windows · NVIDIA GeForce RTX 4080 · `UBO`](../../preview/122_MutableDescriptors.png)

Windows · NVIDIA GeForce RTX 4080 · `UBO`

## 工作原理

可变描述符把一个绑定点允许使用的类型写进布局，更新集合时再指定当前类型。着色器仍然按确定的类型访问资源。本例用两个集合和两条管线交叉组合，让读者分别观察换数据、换读取方式和池容量不足时的处理。

**设备准备**　`mutableDescriptorType` 允许绑定 1 在候选类型中切换。`shaderInt64` 和 `shader64BitIndexing` 分别涉及整数运算和资源索引，检查它们时要区分两种用途。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L20) → [查询和启用特性](Demo.cpp#L23-L82) → [准备资源](Demo.cpp#L84-L175) → [录制命令](Demo.cpp#L177-L195)

## 实现步骤

### 1. 限定允许的类型

绑定 0 固定为存储图像，绑定 1 的列表只允许常量缓冲和存储缓冲。列表第一项为空是为了保持它与两个绑定在布局中的位置对应。 [Demo.cpp · L86–100](Demo.cpp#L86-L100)

```cpp
const VkDescriptorType types[] = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};
const VkMutableDescriptorTypeListEXT choices[2] = {{0, nullptr}, {2, types}};
VkMutableDescriptorTypeCreateInfoEXT mutableTypes{
    VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT};
mutableTypes.mutableDescriptorTypeListCount = 2;
mutableTypes.pMutableDescriptorTypeLists = choices;
const VkDescriptorSetLayoutBinding descriptorBindings[] = {
    {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
    {1, VK_DESCRIPTOR_TYPE_MUTABLE_EXT, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
layoutInfo.pNext = &mutableTypes;
layoutInfo.bindingCount = 2;
layoutInfo.pBindings = descriptorBindings;
VkDescriptorSetLayout binding = VK_NULL_HANDLE;
MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &binding));
```

### 2. 区分集合数量和描述符数量

两类描述符各预留两个，但 `maxSets` 只写 1。开启允许超额分配集合的标志，逐个申请。第二次若返回池空间不足，就创建第二个池并重试，保留实际走过的路径。 [Demo.cpp · L107–141](Demo.cpp#L107-L141)

### 3. 准备两张色表

每张表有 64 个四分量向量。两块缓冲都允许 UBO 和 SSBO 用途，初始时把第一张表作为 UBO、第二张表作为 SSBO 写入各自的集合。 [Demo.cpp · L142–173](Demo.cpp#L142-L173)

### 4. 使用常量缓冲

声明 `std140` 下的未定长数组。按到中心的距离取得环形索引并限制到 0 至 63。此模式用于识别第一张表的暖色分布。 [Uniform.comp · L14–29](../assets/shaders/122_MutableDescriptors/Uniform.comp#L14-L29)

### 5. 改用存储缓冲

以 `std430` 读取相同形状的向量数组。横坐标加纵向波动构成弯曲条带，将索引转换为 64 位再访问。本例数组很小，便于把索引类型和实际占用区分开。 [Storage.comp · L15–31](../assets/shaders/122_MutableDescriptors/Storage.comp#L15-L31)

### 6. 只重写需要变化的槽位

UBO 和 Remap 都选集合 0，分别把绑定 1 更新为常量和存储类型。SSBO 直接选择集合 1。管线选择与描述符当前类型同步变化。 [Demo.cpp · L180–194](Demo.cpp#L180-L194)

```cpp
if (m_Mode != 1)
{
    WriteBuffer(m_Sets[0], 1, m_Colors[0],
        m_Mode == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
}

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Mode == 0 ? m_Uniform : m_Storage);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Sets[m_Mode == 1], 0,
    nullptr);
const Push params = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);

m_Stats = m_Mode == 0 ? "Set 0 / uniform" : m_Mode == 1 ? "Set 1 / storage" : "Set 0 / storage";
m_Stats += m_Extra ? " / extra set" : " / second pool";
```

## 动手验证

在左上角用 `Mode` 切换 `UBO`、`SSBO`、`Remap`。

第一和第三档都用集合0，但槽位从常量缓冲改为存储缓冲。中间档使用集合1，颜色随绑定来源变化。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `UBO` | Set 0 / uniform / extra set |
| `SSBO` | Set 1 / storage / extra set |
| `Remap` | Set 0 / storage / extra set |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停后先从 SSBO 切到 Remap，两档共用存储着色器，条带位置应相同而色表改变。再切回 UBO，仍读第一张表，但图案变成环形。查看状态栏判断第二个集合来自哪个池。

**排查方法**　如果第三档报类型不匹配，检查更新目标是否为集合 0，写入类型是否为存储缓冲，以及调度是否选择了存储管线。不能只改其中一项。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 122_MutableDescriptors
.\build\examples\Release\122_MutableDescriptors.exe
python tools/validate_examples.py --only 122 --exercise --frames 7 --capture
```

主要接口为 `Mutable descriptor type / 64-bit indexing`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · FP8 与 BF16 精度和量化误差](../121_Precision/README.md) · [下一例 · 设备分配清零与显存驻留优先级](../123_PageableMemory/README.md)
