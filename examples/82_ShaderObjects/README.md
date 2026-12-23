# 82 着色器对象与二进制重用

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spiral.comp](../assets/shaders/82_ShaderObjects/Spiral.comp) · [Cells.comp](../assets/shaders/82_ShaderObjects/Cells.comp)

直接绑定计算着色器对象。驱动返回第一段着色器的二进制，将它放入满足 16 字节对齐的内存并在同一设备上重新创建第三个对象。

![82_ShaderObjects · Windows · NVIDIA GeForce RTX 4080 · `Spirals`](../../preview/82_ShaderObjects.png)

Windows · NVIDIA GeForce RTX 4080 · `Spirals`

## 工作原理

本例直接绑定计算着色器对象，三种模式共享同一套资源接口。前两个对象来自不同的 SPIR-V，第三个对象来自第一个对象导出的驱动二进制。固定输入后比较第一和第三种输出，就可以把“换算法”和“换载入方式”分开验证。

**设备准备**　启用 `shaderObject` 后，从 `vkCreateShadersEXT` 跟到 `vkCmdBindShadersEXT`。计算阶段直接绑定对象，三种模式复用相同的资源布局。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L39) → [准备资源](Demo.cpp#L41-L87) → [录制命令](Demo.cpp#L89-L98)

## 实现步骤

### 1. 约定资源接口

检查 `shaderObject`。给 `VkShaderCreateInfoEXT` 填入计算阶段、入口 `main`、一个集合布局和一段推送常量范围。直接绑定着色器对象时，着色器访问的资源与推送常量仍须匹配。 [Demo.cpp · L41–58](Demo.cpp#L41-L58)

### 2. 从源码编译产物创建对象

`Code` 读取两份 SPIR-V。容器元素是 32 位字，接口却接收字节数，因此长度乘四。创建成功的每个句柄都登记到释放队列。 [Demo.cpp · L59–73](Demo.cpp#L59-L73)

### 3. 导出并重新创建

先以空指针查询二进制长度，用 16 字节对齐的块向上取整分配内存，再取回实际内容。创建第三个对象时传真实字节数和二进制类型。这里在同一设备上完成往返，没有假设缓存可跨驱动移植。 [Demo.cpp · L74–85](Demo.cpp#L74-L85)

```cpp
auto get = MODERN_DEVICE(vkGetShaderBinaryDataEXT);
size_t size = 0;
MODERN_CHECK(get(m_Device, m_Shaders[0], &size, nullptr));

struct alignas(16) Block
{
    uint8 bytes[16];
};

std::vector<Block> binary((size + 15) / 16);
MODERN_CHECK(get(m_Device, m_Shaders[0], &size, binary.data()));
create(2, binary.data(), size, VK_SHADER_CODE_TYPE_BINARY_EXT);
```

### 4. 绑定并发出计算

将输出画布转换到 GENERAL 布局，用模式索引选出着色器对象。随后绑定描述符、推送参数，工作组数按 8×8 向上取整。输出由计算着色器直接写入图像。 [Demo.cpp · L91–97](Demo.cpp#L91-L97)

```cpp
TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
VkShaderStageFlagBits stage = VK_SHADER_STAGE_COMPUTE_BIT;
MODERN_DEVICE(vkCmdBindShadersEXT)(cmd, 1, &stage, &m_Shaders[m_Mode]);
vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
const auto p = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
```

### 5. 对照两种图案

螺旋着色器把极角和半径组合为相位，六边形着色器在两组错开网格中选择较近的中心。末端工作组可能越过图像边缘，所以两者都在写入前检查像素坐标。 [Spiral.comp · L16–26](../assets/shaders/82_ShaderObjects/Spiral.comp#L16-L26)

## 动手验证

在左上角用 `Mode` 切换 `Spirals`、`Hex cells`、`Reloaded binary`。

第一和第三种模式使用不同来源的同一着色器，画面应一致。中间切换到另一段蜂窝着色器。

本次 Windows 验证记录为 `Driver binary / 8820 bytes`。

**对照实验**　关闭动画并固定 `Amount`，在 Spirals 和 Reloaded binary 之间来回切换，螺旋形状和色带应一致。Hex cells 应变成另一种图案。记录驱动返回的字节数，区分它和输入 SPIR-V 的长度。

**排查方法**　重新创建失败时，优先核对起始地址对齐、真实长度和创建接口中的代码类型。GPU 辅助验证对驱动二进制有插桩限制，本机额外测试报告两条相关警告。调试着色器内部访问时可先看原始 SPIR-V 路径。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 82_ShaderObjects
.\build\examples\Release\82_ShaderObjects.exe
python tools/validate_examples.py --only 82 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_shader_object`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 可变片元着色率](../81_ShadingRate/README.md) · [下一例 · 在显存中直接写入描述符](../83_DescriptorBuffer/README.md)
