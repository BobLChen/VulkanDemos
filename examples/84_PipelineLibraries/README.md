# 84 图形管线库分段编译与链接

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spectrum.frag](../assets/shaders/84_PipelineLibraries/Spectrum.frag)

分别编译顶点输入、预光栅化、片元着色器和片元输出四个库，再把四者链接为可执行管线。在本例的 `CreateLinkedPipeline` 中逐个创建分区，随后将它们链接起来。

![84_PipelineLibraries · Windows · NVIDIA GeForce RTX 4080 · `Linked`](../../preview/84_PipelineLibraries.png)

Windows · NVIDIA GeForce RTX 4080 · `Linked`

## 工作原理

图形管线可以按状态的归属拆分。顶点读取、光栅化前阶段、片元阶段和输出接口各自先编译成库，再链接成一条可绑定的管线。如此一来，当应用只改变输出混合方式时，有机会复用其余部分。本例额外构建一个完整管线，便于检验拆分后画面有没有变化。

**设备准备**　构造函数登记 `VK_KHR_pipeline_library` 和 `VK_EXT_graphics_pipeline_library`。启用 `graphicsPipelineLibrary` 后，观察四个分区保留了完整管线的哪些字段。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L49) → [准备资源](Demo.cpp#L51-L67) → [录制命令](Demo.cpp#L136-L160)

## 实现步骤

### 1. 建立对照组

准备一份固定状态和两个着色阶段，交给 `CreateLinkedPipeline` 拆分。随后用同一份完整状态调用一次 `vkCreateGraphicsPipelines`，得到对照管线。读取快速链接属性用于显示设备能力。 [Demo.cpp · L51–66](Demo.cpp#L51-L66)

### 2. 列出四个分区

对每个库选定一个子集标志。前两个分区分别处理输入接口和光栅化前的工作，后两个分区处理片元阶段和输出接口。阅读时要区分四个状态分区和实际的两个着色器阶段。 [Demo.cpp · L71–76](Demo.cpp#L71-L76)

```cpp
VkPipeline libraries[4] = {};
const VkGraphicsPipelineLibraryFlagsEXT parts[] = {
    VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT,
    VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT,
    VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT,
    VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT};
```

### 3. 准备每个库的创建信息

复制动态渲染格式信息，只有片元输出库保留颜色格式数组。创建时打上库标志，首个库挂顶点输入和图元装配。即使使用全屏三角形，这两类状态也有各自的归属。 [Demo.cpp · L79–98](Demo.cpp#L79-L98)

### 4. 放置着色器及固定状态

光栅化前库携带顶点阶段、视口、动态状态和光栅化配置。片元库携带片元阶段、深度模板与多重采样信息。输出库再指定采样与混合状态。逐个创建并保留句柄。 [Demo.cpp · L99–124](Demo.cpp#L99-L124)

### 5. 链接可执行管线

把四个句柄放进 `VkPipelineLibraryCreateInfoKHR`，连接到新的创建信息上。最终对象使用公共布局，可以直接交给常规绘制命令。返回 `Build` 之后，使用原始状态创建对照管线。 [Demo.cpp · L126–133](Demo.cpp#L126-L133)

```cpp
VkPipelineLibraryCreateInfoKHR link{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
link.libraryCount = 4;
link.pLibraries = libraries;
VkGraphicsPipelineCreateInfo executable{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
executable.pNext = &link;
executable.layout = m_Layout;
MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &executable, nullptr, &m_Linked));
Own(m_Linked);
```

### 6. 区分编译路径与着色变化

前两档都执行同样的五轮坐标扰动和颜色映射。第三档仍使用链接管线，但通过模式值在片元阶段叠加等值线。 [Spectrum.frag · L18–29](../assets/shaders/84_PipelineLibraries/Spectrum.frag#L18-L29)

## 动手验证

在左上角用 `Mode` 切换 `Linked`、`Monolithic`、`Isolines`。

暂停动画后比较 Linked 与 Monolithic，两条编译路径的画面应该完全一致。第三档强调等高线。

本次 Windows 验证记录为 `4 libraries / fast link`。

**对照实验**　暂停动画，固定 `Amount`，比较 Linked 和 Monolithic。图案应重合。再切到 Isolines 确认模式值仍可改变输出。面板的 fast link 是查询到的能力，不能据此计算节省了多少编译时间。

**排查方法**　若各库能创建但最终链接失败，检查两处布局和采样状态的一致性，以及颜色格式是否由输出库提供。若只有等值线档不同，这是片元代码主动施加的变化。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 84_PipelineLibraries
.\build\examples\Release\84_PipelineLibraries.exe
python tools/validate_examples.py --only 84 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_graphics_pipeline_library`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 在显存中直接写入描述符](../83_DescriptorBuffer/README.md) · [下一例 · 动态渲染内的局部读取](../85_LocalRead/README.md)
