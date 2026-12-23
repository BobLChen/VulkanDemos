# 83 在显存中直接写入描述符

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bloom.comp](../assets/shaders/83_DescriptorBuffer/Bloom.comp)

读取设备给出的布局尺寸、偏移和对齐。通过 vkGetDescriptorEXT 把图像与两个不同的常量缓冲区地址编码到两条记录中。

![83_DescriptorBuffer · Windows · NVIDIA GeForce RTX 4080 · `Coral`](../../preview/83_DescriptorBuffer.png)

Windows · NVIDIA GeForce RTX 4080 · `Coral`

## 工作原理

着色器通过描述符找到资源。这里把一套绑定做成缓冲中的一条记录，记录内同时存放输出图像和配色参数的描述符。两条记录共用同一张输出图，只引用不同的参数缓冲。切换时只改集合起点，无需重写数据。记录内部的位置和编码方式由驱动决定。

**设备准备**　先回看 [75 号](../75_BufferDeviceAddress/README.md)如何取得设备地址。这里的 `bufferDeviceAddress` 给出描述符缓冲的基址，`descriptorBuffer` 允许按布局和偏移从这块内存提取描述符。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L46) → [准备资源](Demo.cpp#L48-L111) → [录制命令](Demo.cpp#L113-L129)

## 实现步骤

### 1. 查询真实布局

检查设备地址与描述符缓冲能力。创建带描述符缓冲标志的布局，绑定 0 是存储图像，绑定 1 是常量缓冲。分别查询布局总尺寸和两个绑定的字节偏移。只知道绑定编号还不足以计算写入位置。 [Demo.cpp · L50–72](Demo.cpp#L50-L72)

### 2. 算出每条记录的步幅

将布局总长向上取整到 `descriptorBufferOffsetAlignment` 的倍数。分配两倍步幅的缓冲，声明资源描述符及设备地址用途。第 `i` 项绑定的写入地址等于映射起点加记录序号乘步幅，再加该绑定的偏移。 [Demo.cpp · L69–76](Demo.cpp#L69-L76)

```cpp
MODERN_DEVICE(vkGetDescriptorSetLayoutSizeEXT)(m_Device, set, &size);
auto offset = MODERN_DEVICE(vkGetDescriptorSetLayoutBindingOffsetEXT);
offset(m_Device, set, 0, &imageOffset);
offset(m_Device, set, 1, &paramsOffset);
const auto alignment = props.descriptorBufferOffsetAlignment;
m_Stride = (size + alignment - 1) & ~(alignment - 1);
m_Records = NewBuffer(2 * m_Stride,
    VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
```

### 3. 编码共用图像

为两套配色各准备 16 字节常量。先将画布视图和 GENERAL 布局写入图像描述信息，再让 `vkGetDescriptorEXT` 把驱动需要的字节写进当前记录的图像槽。 [Demo.cpp · L78–90](Demo.cpp#L78-L90)

### 4. 编码参数地址

使用参数缓冲的设备地址和 16 字节范围。根据鲁棒访问开关选择描述符字节数，然后编码到第二个偏移。创建计算管线时也要声明使用描述符缓冲。 [Demo.cpp · L91–109](Demo.cpp#L91-L109)

### 5. 在两条记录间切换

先绑定记录缓冲的设备地址，再指定集合对应的缓冲索引和记录偏移。这里索引始终为零，偏移为零或一个步幅。Alternate 根据时间在两者之间轮换。 [Demo.cpp · L118–127](Demo.cpp#L118-L127)

```cpp
binding.address = Address(m_Records);
binding.usage = VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT;
MODERN_DEVICE(vkCmdBindDescriptorBuffersEXT)(cmd, 1, &binding);
const uint32 index = 0;
const VkDeviceSize offset = m_Stride * (m_Mode == 2 ? (int(m_Seconds * 2) % 2) : m_Mode);
MODERN_DEVICE(vkCmdSetDescriptorBufferOffsetsEXT)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1,
    &index, &offset);
const auto p = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
```

### 6. 观察配色数据

`palette.rgb` 控制发光颜色，第四分量参与角向周期。切换配色后轮廓的波峰数也会从 5 变为 9，这可用来检查着色器是否真的读到了另一组常量。 [Bloom.comp · L13–32](../assets/shaders/83_DescriptorBuffer/Bloom.comp#L13-L32)

## 动手验证

在左上角用 `Mode` 切换 `Coral`、`Abyss`、`Alternate`。

两朵光环的颜色和瓣数来自不同记录。切换时只改变绑定偏移，不重新分配或更新描述符集。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Coral` | Record offset 0 / stride 64 |
| `Abyss` | Record offset 64 / stride 64 |
| `Alternate` | Record offset 0 / stride 64 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停后切换 Coral 和 Abyss，对照面板偏移与波峰数。再恢复动画进入 Alternate，观察偏移是否约每半秒跳一次。实测步幅只是该设备的查询结果。

**排查方法**　画面全黑时，先核对图像布局、记录的绑定偏移和描述符字节数。若第一条有效而第二条无效，重点检查步幅对齐。本例在额外的 GPU 辅助验证中出现过一条描述符空间预留警告。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 83_DescriptorBuffer
.\build\examples\Release\83_DescriptorBuffer.exe
python tools/validate_examples.py --only 83 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_descriptor_buffer`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 着色器对象与二进制重用](../82_ShaderObjects/README.md) · [下一例 · 图形管线库分段编译与链接](../84_PipelineLibraries/README.md)
