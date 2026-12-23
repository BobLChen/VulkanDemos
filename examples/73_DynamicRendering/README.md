# 73 动态渲染与分栏构图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Screen.vert](../assets/shaders/73_DynamicRendering/Screen.vert) · [Sunset.frag](../assets/shaders/73_DynamicRendering/Sunset.frag)

目标是把上一例的传统渲染流程改为 Vulkan 1.3 动态渲染。先画一幅山景，再在同一个渲染区间画出三联画。学完后，可以在自己的工程里独立完成从申请特性到提交绘制的改动。

![73_DynamicRendering · Windows · NVIDIA GeForce RTX 4080 · `Panorama`](../../preview/73_DynamicRendering.png)

Windows · NVIDIA GeForce RTX 4080 · `Panorama`

<details>
<summary>查看 Android 真机截图</summary>

![73_DynamicRendering · Android · Adreno 740 · Panorama](../../preview/73_DynamicRendering_Android.png)

Android · Adreno 740 · Panorama

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 73 --exercise --frames 7 --logs build/validation/73-frame7
```

</details>

## 工作原理

先回看 [72 号的命令录制](../72_MeshLOD/MeshLodDemo.cpp)。传统绘制开始时要给出渲染通道和帧缓冲。本例把两个决定分开。创建管线时约定颜色格式，录制命令时才指定实际的图像视图、渲染范围和清屏方式。换用相同格式和采样数的视图，可以继续使用这条管线。

| 要做的事 | 72 号网格绘制 | 73 号山景绘制 |
|---|---|---|
| 告诉管线写到哪里 | 关联渲染通道和子通道 | 用 `VkPipelineRenderingCreateInfo` 声明附件格式 |
| 选定本帧目标 | 帧缓冲引用附件 | `VkRenderingAttachmentInfo::imageView` 直接引用视图 |
| 管理图像布局 | 渲染通道描述附件的初始、使用和最终布局 | 显式记录屏障，并填写附件实际使用的布局 |
| 包围绘制命令 | `vkCmdBeginRenderPass` 和 `vkCmdEndRenderPass` | `vkCmdBeginRendering` 和 `vkCmdEndRendering` |

本课始终只用一个视口。每画一格就重新设置视口和裁剪矩形，无需启用 `multiViewport`。山景写入离屏画布。最后的窗口合成仍使用引擎的渲染通道，便于复用界面和呈现逻辑。

按执行顺序阅读　[应用版本](Demo.cpp#L11-L18) → [查询和启用特性](Demo.cpp#L21-L40) → [准备资源](Demo.cpp#L42-L46) → [录制命令](Demo.cpp#L173-L199)

## 实现步骤

### 1. 先查设备，再启用动态渲染

[构造函数](Demo.cpp#L11-L18) 指定 Vulkan 1.3，将本例的特性检查和设备请求交给引擎。本例走核心路径，无需额外申请 `VK_KHR_dynamic_rendering` 扩展名。查询时把 1.3 结构接到 `VkPhysicalDeviceFeatures2`，读取驱动填写的 `dynamicRendering`。缺少这一位时，立即返回缺失名称。 [Demo.cpp · L24–38](Demo.cpp#L24-L38)

```cpp
VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
supported.pNext = &supportedVulkan13;
// Vulkan 1.3 的核心路径。设备报告支持后，还要在创建设备时主动开启此项。
vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

if (!supportedVulkan13.dynamicRendering)
{
    return "dynamicRendering";
}

m_Vulkan13.dynamicRendering = VK_TRUE;
// 引擎把这条启用链传给 VkDeviceCreateInfo::pNext。查询结果保留在局部变量中。
m_DeviceFeatures.pNext = &m_Vulkan13;
```

注意两条链的寿命。局部变量 `supportedVulkan13` 保存设备报告的能力。成员 [m_DeviceFeatures 和 m_Vulkan13](../common/modern/Profile.h#L15-L18) 保存准备启用的能力，直到创建逻辑设备时仍然存在。移植到自己的工程时，已有 `VkPhysicalDeviceVulkan13Features` 就在原结构上设置 `dynamicRendering`，保留其他功能位和后续的 `pNext` 链。

在 [启动时](../../Engine/Monkey/Launch/Launch.cpp#L36-L46) 交出成员地址后，引擎会在选择物理设备时[回调本例](../common/modern/Profile.h#L102)。选定设备后，`VkDeviceCreateInfo::pNext` 指向这份请求，`pEnabledFeatures` 留空。Vulkan 1.0 基础特性放在 `VkPhysicalDeviceFeatures2::features`。 [VulkanDevice.cpp · L94–98](../../Engine/Monkey/Vulkan/VulkanDevice.cpp#L94-L98)

```cpp
if (m_PhysicalDeviceFeatures2) {
	deviceInfo.pNext            = m_PhysicalDeviceFeatures2;
	deviceInfo.pEnabledFeatures = nullptr;
	m_PhysicalDeviceFeatures2->features = m_PhysicalDeviceFeatures;
}
```

在 [vkCreateDevice](../../Engine/Monkey/Vulkan/VulkanDevice.cpp#L199) 处下断点，沿 `deviceInfo.pNext` 找到 1.3 结构，核对 `dynamicRendering` 是否为真。框架还会启用 [synchronization2 和 maintenance4](../common/modern/Profile.h#L79-L80)，其中前者用于第 4 步的屏障。设备就绪后，[Lab::Init](../common/modern/Lab.cpp#L41-L48) 取得命令入口，并创建可用作颜色附件和采样图像的画布。

### 2. 声明着色器接口

`CreatePipelineLayout` 预留一段推送常量，只有片元阶段读取。顶点阶段根据 `gl_VertexIndex` 生成一个覆盖视口的三角形，因此顶点输入为空。这里把动态视口和裁剪矩形也加入管线，稍后才能逐格调整。 [Demo.cpp · L48–115](Demo.cpp#L48-L115)

### 3. 给管线声明颜色格式

取出画布的实际格式，声明一个颜色附件。把这份声明挂到图形管线的 `pNext`，令 `renderPass` 为空。此时还没有绑定任何视图。 [Demo.cpp · L117–127](Demo.cpp#L117-L127)

```cpp
const VkFormat colorFormat = m_Canvas->format;
VkPipelineRenderingCreateInfo rendering = {};
rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
rendering.colorAttachmentCount = 1;
rendering.pColorAttachmentFormats = &colorFormat;

VkGraphicsPipelineCreateInfo pipelineInfo = {};
pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
pipelineInfo.pNext = &rendering;
pipelineInfo.renderPass = VK_NULL_HANDLE;
pipelineInfo.layout = m_Layout;
```

接下来补齐两个着色阶段、顶点输入、光栅化、混合和动态状态，再调用 `vkCreateGraphicsPipelines`。本例没有深度或模板附件。 [Demo.cpp · L128–143](Demo.cpp#L128-L143)

### 4. 让画布进入可写布局

动态渲染不会自动转换附件布局。首帧从 `UNDEFINED` 开始，之前的像素可以丢弃。后续帧需要等窗口合成在片元阶段读完这张图，再切换到颜色输出阶段写入。将新旧布局、图像和子资源范围填入 `VkImageMemoryBarrier2`，用 `vkCmdPipelineBarrier2` 记录转换，并保存新布局。 [Demo.cpp · L145–171](Demo.cpp#L145-L171)

### 5. 指定本帧真正要写的视图

让 `imageView` 指向这张画布，`imageLayout` 与上一步的目标布局相同。选择 `CLEAR` 让分隔线处露出底色，选择 `STORE` 让后面的合成能读到结果。`renderArea` 覆盖整张画布。 [Demo.cpp · L179–192](Demo.cpp#L179-L192)

```cpp
VkRenderingAttachmentInfo color = {};
color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
color.imageView = m_Canvas->imageView;
color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
color.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

VkRenderingInfo rendering = {};
rendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
rendering.renderArea.extent = m_Extent;
rendering.layerCount = 1;
rendering.colorAttachmentCount = 1;
rendering.pColorAttachments = &color;
```

### 6. 一次开始，一次结束

先用 `vkCmdBeginRendering` 进入渲染区间，绑定管线，画完所有面板后再结束。若把开始和结束移入循环并保留全画布清屏，后一次绘制会抹掉前一格。 [Demo.cpp · L194–197](Demo.cpp#L194-L197)

```cpp
vkCmdBeginRendering(cmd, &rendering);
vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Mountains);
DrawPanels(cmd);
vkCmdEndRendering(cmd);
```

### 7. 逐格设置视口并发出绘制

进入 [DrawPanels](Demo.cpp#L201-L227)。用窗口宽度分别计算左右端点，扣掉间隙后再求宽高比。视口决定坐标映射，裁剪矩形限制能写入的像素。每次绘制都更新常量中的宽高比和面板编号。 [Demo.cpp · L213–225](Demo.cpp#L213-L225)

```cpp
const uint32 left = m_Extent.width * i / panels + gap;
const uint32 width = m_Extent.width * (i + 1) / panels - left - gap;
const uint32 height = m_Extent.height - 2 * gap;
VkViewport viewport = {float(left), float(gap), float(width), float(height), 0.0f, 1.0f};
VkRect2D scissor = {{int32(left), int32(gap)}, {width, height}};
vkCmdSetViewport(cmd, 0, 1, &viewport);
vkCmdSetScissor(cmd, 0, 1, &scissor);

Push params = Params();
params.aspect = float(width) / float(height);
params.data[0] = float(i);
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(params), &params);
vkCmdDraw(cmd, 3, 1, 0, 0);
```

### 8. 对照着色器和最终画面

[Screen.vert](../assets/shaders/73_DynamicRendering/Screen.vert#L5-L9) 从三个顶点得到 UV 坐标 (0,0)、(2,0)、(0,2)。视口内插值覆盖 0 到 1。[Sunset.frag](../assets/shaders/73_DynamicRendering/Sunset.frag#L32-L58) 用宽高比校正太阳的轮廓，按远近叠加七层山脊，并根据面板编号改变相位和颜色。

最后，框架将画布 [切换到采样布局并合成](../common/modern/Lab.cpp#L134-L155)。在帧调试器中，应先看到山景的动态渲染，再看到 [窗口与界面的传统通道](../common/modern/Lab.cpp#L191-L212)。

## 动手验证

在左上角用 `Mode` 切换 `Panorama`、`Diptych`、`Triptych`。

第一步固定在 Panorama，先确认整幅山景可见。再选择 Triptych，把 `Amount` 调到 0。以 1280×720 的窗口为例，间距参数为 6，中间格左右边界是 432 和 847，宽 415、高 708，传给着色器的宽高比约为 0.586。

**对照实验**　暂停动画，依次选择单幅和三联画。比较同一面板内太阳的水平与垂直直径，再拖动 `Amount`。太阳应保持圆形，山脊与间隙变化。试着只修改清屏颜色。分隔线会改变，太阳和山脊仍由片元着色器着色。

**排查方法**　如果只有第一格正常，先检查每次绘制前是否同时更新了视口、裁剪矩形和推送常量。若前一格被清掉，确认 `vkCmdBeginRendering` 在循环外。窗口合成仍有传统渲染通道，调试时请定位到山景的绘制。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 73_DynamicRendering
.\build\examples\Release\73_DynamicRendering.exe
python tools/validate_examples.py --only 73 --exercise --frames 7 --capture
```

主要接口为 `vkCmdBeginRendering` 与 `vkCmdEndRendering`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [下一例 · 时间线信号量与同步 2](../74_TimelineSubmission/README.md)
