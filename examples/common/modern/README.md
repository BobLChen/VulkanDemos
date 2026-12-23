# 现代 Vulkan 示例

[逐项对照 279 条注册表记录](../../../document/VULKAN_FEATURES.md) · [Windows 构建](../../../document/BUILD_Windows.md) · [Android 构建](../../../document/BUILD_Android.md) · [原有 1–72 号](../../README.md)

73–155 号共 83 个独立程序。由 73 号入门，对比 2 号的渲染通道和帧缓冲。74 号演示提交和同步，79、82、83 号分别演示网格着色、着色器对象和描述符缓冲区。希望按扩展名查找时，先运行 105 号。名称已在旧注册表中的时间线信号量、缓冲区设备地址、描述符索引、片元着色率和光线查询等也有配套示例。

[83 篇截图索引](../../../README.md#现代示例图集) · [浏览全部原图](../../../preview) · [直接运行](#运行)

| [73 · 从一次全屏绘制开始](../../73_DynamicRendering/README.md) | [115 · 用 CPU 复算矩阵](../../115_CooperativeMatrix/README.md) | [140 · 沿快门时间采样](../../140_MotionBlur/README.md) |
|:---:|:---:|:---:|
| [![73_DynamicRendering](../../../preview/73_DynamicRendering.png)](../../73_DynamicRendering/README.md) | [![115_CooperativeMatrix](../../../preview/115_CooperativeMatrix.png)](../../115_CooperativeMatrix/README.md) | [![140_MotionBlur](../../../preview/140_MotionBlur.png)](../../140_MotionBlur/README.md) |

## 怎么读这些教程

每篇先给出实测画面和实验原理，再沿实际调用顺序讲解 C++ 与着色器代码。步骤末尾的文件名可以跳到对应行。用“对照实验”预测切换前后的变化，最后核对画面或日志。如果结果不符，按“排查方法”逐项缩小范围。

| 想解决的问题 | 建议顺序 |
|---|---|
| 一帧怎样画出来，GPU 如何知道什么时候可以读写 | [73 动态渲染与多视口构图](../../73_DynamicRendering/README.md) → [74 时间线信号量与同步 2](../../74_TimelineSubmission/README.md) → [75 按设备地址遍历 GPU 粒子链](../../75_BufferDeviceAddress/README.md) → [77 GPU 剔除与间接绘制计数](../../77_IndirectCount/README.md) |
| 怎样把材质、缓冲和图像交给着色器 | [76 可变长度描述符数组与非一致索引](../../76_BindlessMaterials/README.md) → [83 在显存中直接写入描述符](../../83_DescriptorBuffer/README.md) → [120 描述符堆与按索引推送数据](../../120_DescriptorHeap/README.md) → [122 可变描述符、运行时常量数组与64位索引](../../122_MutableDescriptors/README.md) |
| 怎样比较 GPU 结果与手算值 | [115 子组协作矩阵乘加与逐元素校验](../../115_CooperativeMatrix/README.md) → [138 协作向量矩阵乘法](../../138_CooperativeVector/README.md) → [139 张量块解码与协作矩阵归约](../../139_TensorDecode/README.md) |
| 从一次相交查询到整张光追图像 | [100 光线查询与实例级阴影](../../100_RayQueries/README.md) → [101 光追管线、着色器绑定表与位置获取](../../101_TracePipeline/README.md) → [140 快门采样与带时间的射线](../../140_MotionBlur/README.md) → [142 二态透明度微映射](../../142_OpacityMap/README.md) |
| 视频从配置到像素还原要经过哪些步骤 | [144 四种视频解码会话](../../144_VideoDecode/README.md) → [145 三种视频编码会话与质量等级](../../145_VideoEncode/README.md) → [146 H.264 单帧编码、解码与误差图](../../146_VideoRoundTrip/README.md) |
| 如何比较桌面和手机上的同一功能 | [97 低位宽纹理与 HDR 块压缩](../../97_TextureFormats/README.md) → [109 高通图像滤波与实际图块尺寸](../../109_BoxFilter/README.md) → [149 窗口与无窗口呈现能力](../../149_SurfaceQuery/README.md) → [150 移动片段密度图的高精度区域](../../150_DensityOffset/README.md) |

## 跟一帧走完公共框架

1. **核对设备能力。** 示例构造函数通过 [Profile.h](Profile.h#L36-L95) 的 `Attach` 与 `Need` 记录结构和功能位。检查阶段先查询支持情况，再为创建设备保留请求项及框架依赖。如果初始化失败，先查看日志中的第一项缺失能力。
2. **建好画布。** [Lab::Init](Lab.cpp#L24-L63) 准备一张 RGBA8 画布和显示材质。校验模式还分配像素回读缓冲。随后进入各例的 `Build`，可从 [Resources.cpp](Resources.cpp#L137-L280) 追踪图形与计算管线创建。
3. **录制这一帧。** [Controls](Lab.cpp#L82-L102) 先更新模式和参数，[Loop](Lab.cpp#L105-L116) 再调用 `Record`。图形示例通常用 [Begin 和 End](Lab.cpp#L233-L255) 包围绘制。使用 [Kernel](Kernel.h#L18-L30) 的计算示例则把画布转为通用布局再调度。
4. **将场景和面板分开检查。** [录制尾部](Lab.cpp#L117-L139) 在首轮各模式及帧号 5 把画布复制到回读缓冲，然后才合成界面并呈现。左上角的统计文字在录制前生成，自动遍历时可能显示前一帧的数据。逐帧核对应读同帧的 `scene frame` 日志。
5. **解释校验结果。** [Inspect](Lab.cpp#L146-L160) 中的 `changed` 统计颜色不同于本帧首像素的位置数，`rgb` 是三通道总和。基础检查要求前者大于 16 且后者大于 0。这个检查能发现单色空图。矩阵、视频、解压等示例还会在 `AfterPresent` 或 `CheckResult` 核对具体数值。
6. **结束时释放资源。** [Lab::Exist](Lab.cpp#L71-L80) 先释放显示对象，再逆序执行登记的清理函数。理解这一步有助于检查依赖关系，例如要先销毁视图再释放底层图像。

## 运行

Windows 需要 C++17 和 1.4.370 或更新的 SDK 头文件。运行时至少需要 Vulkan 1.3，包括动态渲染、同步 2 和 maintenance4。单项示例还会在 [构造函数](../../73_DynamicRendering/Demo.cpp) 中声明所需扩展及功能位，部分需要 1.4。支持的条目随 GPU、驱动、队列和格式而变。运行前由 [Profile.h](Profile.h) 逐块查询特性，扩展特性链只保留申请的位和框架依赖。Vulkan 1.0 的基础功能位沿用引擎原本的启用方式。Android 通过同一份配置筛选下面标记的 24 个项目。

在仓库根目录执行下列命令。建好解决方案后也可以直接选择单个目标。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -T host=x64
cmake --build build --config Release --parallel 8 --target modern_demos
.\build\examples\Release\73_DynamicRendering.exe
.\build\examples\Release\105_FeatureAtlas.exe --entry=VK_KHR_dynamic_rendering
.\build\examples\Release\105_FeatureAtlas.exe --api13 --vendor=0x1002 --entry=VK_AMD_shader_early_and_late_fragment_tests
python tools/compile_shaders.py
python tools/validate_examples.py --only 73 74 105 --rebuilt --exercise --frames 7 --capture
python tools/validate_examples.py --predecessor --rebuilt --exercise --frames 7 --capture
```

- 用 Mode 切换工作方式，Amount 调整参数，Animate 开关动画。默认交互窗口持续运行。独立程序的 `--frames=7 --exercise` 可按帧遍历模式。102、111、142 号加 `--predecessor` 分别改用早期 NV、EXT、EXT 接口。
- [Lab.cpp](Lab.cpp) 负责帧循环、交换链、面板和场景检查。[Resources.cpp](Resources.cpp) 封装常见资源。首轮切换会在叠加界面之前回读场景，检查有效像素。算术、视频和解压等另有数值核对。校验结果只适用于实际运行的路径。
- 97 号在手机上展示 ASTC HDR。109、150 号的 QCOM 路径在支持扩展的 Android 设备上运行，Windows 展示参考结果。154 号要用符合条件的 AMD 设备。155 号需要 Khronos 验证层。
- 125–127、149 号的可用呈现模式和时序反馈取决于窗口系统。没有时序数据时不能据此评价延迟。135 号不主动触发设备丢失。140 号用带时间的射线采样快门，几何体保持静止。143 号只查询内存需求。144、145 号创建编解码会话，146 号才会把 NV12 图像经 H.264 编码再解码，并逐样本比较。
- 105 号可逐项查询实例和设备扩展、核心版本与特性位。扩展名未列出时仍可能有核心路径。枚举成功也不能替代接口调用。可用 [离线逐项实验](../../105_FeatureAtlas/README.md#离线逐项实验) 比较多台设备和切换依赖。目录、功能位和依赖来自同一份注册表快照。要复核版本，请将 [1.2.176](https://raw.githubusercontent.com/KhronosGroup/Vulkan-Docs/v1.2.176/xml/vk.xml) 和 [1.4.372](https://raw.githubusercontent.com/KhronosGroup/Vulkan-Docs/v1.4.372/xml/vk.xml) 的原始文件作为参数传入 `python tools/vulkan_inventory.py baseline.xml registry.xml --check`。脚本先核对文件散列，再比对生成结果。去掉 `--check` 可按 [专题注释](../../105_FeatureAtlas/topics.tsv) 重新生成对照表和 [查询代码](../../105_FeatureAtlas/Registry.inc)。

## 怎样复现截图

- Windows 主图位于 `preview/<工程名>.png`，使用七帧遍历的末帧。由 [ExerciseOption](../../../Engine/Monkey/Demo/DemoBase.cpp#L7-L21) 可知，最后一帧编号为 6，按模式总数取余。三档示例回到首档，四档的 105、144 号停在第三档。关闭 `Animate` 可单独对比模式。
- 24 个移动示例在教程中附有 `_Android.png`。按 [Android 构建与真机校验](../../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行下方命令。150 号另保留负、正偏移的两张截图，方便对照粗粒度区域。
- 102、111、142 号的 `_Predecessor.png` 来自早期接口路径。参见上方 Windows 命令中的 `--predecessor`。图像、颜色和查询值可能随驱动而变，请以各篇给出的判断条件核对。

```powershell
python tools/validate.py --only 73 74 105 109 149 150 --exercise --frames 7 --logs build/validation/modern
```

## 绘制、同步与 GPU 驱动渲染

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [73_DynamicRendering](../../73_DynamicRendering/README.md) | 动态渲染与多视口构图 | `vkCmdBeginRendering / EndRendering` | Windows · Android |
| [74_TimelineSubmission](../../74_TimelineSubmission/README.md) | 时间线信号量与同步 2 | `vkQueueSubmit2 / vkCmdCopyBuffer2` | Windows · Android |
| [75_BufferDeviceAddress](../../75_BufferDeviceAddress/README.md) | 按设备地址遍历 GPU 粒子链 | `bufferDeviceAddress / scalarBlockLayout` | Windows · Android |
| [76_BindlessMaterials](../../76_BindlessMaterials/README.md) | 可变长度描述符数组与非一致索引 | `descriptorIndexing / nonuniformEXT` | Windows · Android |
| [77_IndirectCount](../../77_IndirectCount/README.md) | GPU 剔除与间接绘制计数 | `vkCmdDrawIndirectCount` | Windows · Android |
| [78_DynamicVertex](../../78_DynamicVertex/README.md) | 动态顶点输入与光栅状态 | `vkCmdSetVertexInputEXT / extended dynamic state 1 + 2` | Windows · Android |
| [79_MeshShading](../../79_MeshShading/README.md) | 任务着色器与网格簇剔除 | `VK_EXT_mesh_shader` | Windows |
| [80_Barycentrics](../../80_Barycentrics/README.md) | 片元重心坐标与解析线框 | `VK_KHR_fragment_shader_barycentric` | Windows |
| [81_ShadingRate](../../81_ShadingRate/README.md) | 可变片元着色率 | `VK_KHR_fragment_shading_rate` | Windows · Android |

## 着色器、管线与资源更新

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [82_ShaderObjects](../../82_ShaderObjects/README.md) | 着色器对象与二进制重用 | `VK_EXT_shader_object` | Windows |
| [83_DescriptorBuffer](../../83_DescriptorBuffer/README.md) | 在显存中直接写入描述符 | `VK_EXT_descriptor_buffer` | Windows |
| [84_PipelineLibraries](../../84_PipelineLibraries/README.md) | 图形管线库分段编译与链接 | `VK_EXT_graphics_pipeline_library` | Windows |
| [85_LocalRead](../../85_LocalRead/README.md) | 动态渲染内的局部读取 | `Vulkan 1.4 / dynamicRenderingLocalRead` | Windows |
| [86_HostImageCopy](../../86_HostImageCopy/README.md) | 主机与最优平铺图像直接拷贝 | `Vulkan 1.4 / hostImageCopy + mapMemory2` | Windows |
| [87_PushDescriptors](../../87_PushDescriptors/README.md) | 推送描述符和维护扩展 6 | `Push descriptors / maintenance6` | Windows · Android |
| [88_InlineUniform](../../88_InlineUniform/README.md) | 内联常量块与模板更新 | `inlineUniformBlock / descriptor update template` | Windows · Android |

## 着色语言、格式与管线反馈

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [89_SubgroupRotate](../../89_SubgroupRotate/README.md) | 子组循环移位与簇内交换 | `Vulkan 1.4 / shaderSubgroupRotate` | Windows |
| [90_IntegerDot](../../90_IntegerDot/README.md) | 整数点积与四通道打包运算 | `shaderIntegerDotProduct / OpUDot` | Windows · Android |
| [91_WorkgroupMemory](../../91_WorkgroupMemory/README.md) | 工作组共享内存清零与子组归约 | `zeroInitializeWorkgroupMemory / subgroup arithmetic` | Windows · Android |
| [92_HelperInvocations](../../92_HelperInvocations/README.md) | 片元降级与终止 | `shaderDemoteToHelperInvocation / shaderTerminateInvocation` | Windows · Android |
| [93_IndexedLines](../../93_IndexedLines/README.md) | 八位索引、实例分频与线段光栅化 | `Line rasterization / divisor / indexTypeUint8` | Windows · Android |
| [94_PipelineFeedback](../../94_PipelineFeedback/README.md) | 管线编译反馈、工具及私有数据 | `pipelineCreationFeedback / privateData / toolingInfo` | Windows · Android |
| [95_PipelineBinary](../../95_PipelineBinary/README.md) | 捕获、导出和重建管线二进制 | `VK_KHR_pipeline_binary / shader module identifier` | Windows |
| [96_RobustDescriptors](../../96_RobustDescriptors/README.md) | 空描述符与逐管线鲁棒性 | `pipelineRobustness / VK_KHR_robustness2` | Windows |
| [97_TextureFormats](../../97_TextureFormats/README.md) | 低位宽纹理与 HDR 块压缩 | `Format features 2 / A4R4G4B4 / ASTC HDR` | Windows · Android |
| [98_PlanarColor](../../98_PlanarColor/README.md) | 双平面 4:4:4 色彩转换 | `Y′CbCr 4:4:4 / maintenance4` | Windows |
| [99_FloatControls](../../99_FloatControls/README.md) | 浮点运算约束与分支提示 | `FloatControls2 / shaderExpectAssume` | Windows |

## 光线、时间与能力查询

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [100_RayQueries](../../100_RayQueries/README.md) | 光线查询与实例级阴影 | `VK_KHR_ray_query / VK_KHR_acceleration_structure` | Windows · Android |
| [101_TracePipeline](../../101_TracePipeline/README.md) | 光追管线、着色器绑定表与位置获取 | `Ray tracing pipeline / position fetch / maintenance1` | Windows |
| [102_InvocationReorder](../../102_InvocationReorder/README.md) | 光追命中对象与调用重排 | `VK_EXT_ray_tracing_invocation_reorder` | Windows |
| [103_TexelAlignment](../../103_TexelAlignment/README.md) | 纹素缓冲区对齐和非语义调试信息 | `texelBufferAlignment / non-semantic debug info` | Windows · Android |
| [104_QueueTiming](../../104_QueueTiming/README.md) | 队列优先级查询与校准时间戳 | `global priority / calibrated timestamps / protected access` | Windows |
| [105_FeatureAtlas](../../105_FeatureAtlas/README.md) | Vulkan 版本差异与实时能力地图 | `Vulkan 1.2.176 to 1.4.372` | Windows · Android |

## 光栅状态与命令录制

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [106_ClipVolumes](../../106_ClipVolumes/README.md) | 深度裁剪空间和独立钳制 | `VK_EXT_depth_clip_control / depth clip enable` | Windows · Android |
| [107_MinimumLod](../../107_MinimumLod/README.md) | 最小纹理层级与边框分量映射 | `VK_EXT_image_view_min_lod` | Windows · Android |
| [108_SubgroupFlow](../../108_SubgroupFlow/README.md) | 子组内统一控制流与活跃线程 | `VK_KHR_shader_subgroup_uniform_control_flow` | Windows · Android |
| [109_BoxFilter](../../109_BoxFilter/README.md) | 高通图像滤波与实际图块尺寸 | `Box filter / tile properties` | Windows · Android |
| [110_MultiDraw](../../110_MultiDraw/README.md) | 一次提交多组绘制与实际图元计数 | `VK_EXT_multi_draw / primitivesGeneratedQuery` | Windows |
| [111_DepthRange](../../111_DepthRange/README.md) | 深度钳制区间、偏移单位与可见性 | `Depth clamp range / depth bias control` | Windows |
| [112_NestedCommands](../../112_NestedCommands/README.md) | 次级命令嵌套和混合渲染 | `Nested command buffers / maintenance7 + 10` | Windows |
| [113_GeneratedCommands](../../113_GeneratedCommands/README.md) | 设备生成的计算命令序列 | `VK_EXT_device_generated_commands` | Windows |
| [114_AddressCommands](../../114_AddressCommands/README.md) | 按设备地址复制、间接复制与调度 | `Device address commands / copy memory indirect` | Windows |

## 并行计算、精度与资源布局

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [115_CooperativeMatrix](../../115_CooperativeMatrix/README.md) | 子组协作矩阵乘加与逐元素校验 | `VK_KHR_cooperative_matrix / FP16 x FP16 to FP32` | Windows |
| [116_ComputeDerivatives](../../116_ComputeDerivatives/README.md) | 计算着色器的空间导数 | `VK_KHR_compute_shader_derivatives` | Windows |
| [117_QuadControl](../../117_QuadControl/README.md) | 四线程组投票与强制控制流汇合 | `Quad control / maximal reconvergence` | Windows |
| [118_SplitBarrier](../../118_SplitBarrier/README.md) | 分离式屏障与子组分区归约 | `Split barrier / partitioned subgroup` | Windows |
| [119_LongVectors](../../119_LongVectors/README.md) | 长向量、复制构造和融合乘加 | `Long vectors / replicated composites / FMA` | Windows |
| [120_DescriptorHeap](../../120_DescriptorHeap/README.md) | 描述符堆与按索引推送数据 | `VK_EXT_descriptor_heap` | Windows |
| [121_Precision](../../121_Precision/README.md) | FP8 与 BF16 精度和量化误差 | `VK_EXT_shader_float8 / VK_KHR_shader_bfloat16` | Windows |
| [122_MutableDescriptors](../../122_MutableDescriptors/README.md) | 可变描述符、运行时常量数组与64位索引 | `Mutable descriptor type / 64-bit indexing` | Windows |
| [123_PageableMemory](../../123_PageableMemory/README.md) | 设备分配清零与显存驻留优先级 | `Zero initialize / pageable device local memory` | Windows |
| [124_VolumeViews](../../124_VolumeViews/README.md) | 三维图像切片视图与通用布局 | `3D sliced views / unified layouts / extended flags` | Windows |

## 呈现、附件、队列与诊断

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [125_PresentWait](../../125_PresentWait/README.md) | 呈现编号、等待和逐帧围栏 | `Present ID / wait 1 + 2 / swapchain maintenance` | Windows |
| [126_PresentModes](../../126_PresentModes/README.md) | 动态呈现模式与刷新间隔查询 | `Swapchain maintenance / FIFO latest ready / timing` | Windows |
| [127_LatencyMarkers](../../127_LatencyMarkers/README.md) | 低延迟标记与呈现节奏 | `VK_NV_low_latency2 / NV_present_metering` | Windows |
| [128_AttachmentFeedback](../../128_AttachmentFeedback/README.md) | 在同一颜色附件上读写 | `Attachment feedback loop / dynamic aspect` | Windows |
| [129_CustomResolve](../../129_CustomResolve/README.md) | 自定义多重采样解析 | `VK_EXT_custom_resolve / unused attachments` | Windows |
| [130_VertexCompatibility](../../130_VertexCompatibility/README.md) | 非对齐顶点和自定义重启索引 | `Legacy vertex attributes / restart / robustness` | Windows |
| [131_DiscardRegions](../../131_DiscardRegions/README.md) | 丢弃矩形与反向裁剪 | `VK_EXT_discard_rectangles / NV_scissor_exclusive` | Windows |
| [132_CubeSeams](../../132_CubeSeams/README.md) | 立方体贴图接缝 | `EXT_non_seamless_cube_map / NVX_image_view_handle` | Windows |
| [133_DepthTransfer](../../133_DepthTransfer/README.md) | 线性颜色附件复制到深度图 | `KHR_maintenance8 / NV_linear_color_attachment` | Windows |
| [134_QueueThreads](../../134_QueueThreads/README.md) | 多线程提交到同一队列 | `VK_KHR_internally_synchronized_queues` | Windows |
| [135_DeviceDiagnostics](../../135_DeviceDiagnostics/README.md) | 显存绑定、检查点和故障轮询 | `KHR_device_fault / binding reports / checkpoints` | Windows |

## 向量、矩阵与光追进阶

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [136_AtomicVectors](../../136_AtomicVectors/README.md) | 半精度向量原子操作与计算优先级 | `NV FP16 atomics / occupancy / push constant bank` | Windows |
| [137_ConstantData](../../137_ConstantData/README.md) | SPIR-V 常量数据与字节寻址 | `ConstantDataKHR / RawAccessChainNV / forward references` | Windows |
| [138_CooperativeVector](../../138_CooperativeVector/README.md) | 协作向量矩阵乘法 | `NV_cooperative_vector / FP16` | Windows |
| [139_TensorDecode](../../139_TensorDecode/README.md) | 张量块解码与协作矩阵归约 | `NV_cooperative_matrix2 / decode vector` | Windows |
| [140_MotionBlur](../../140_MotionBlur/README.md) | 快门采样与带时间的射线 | `NV_ray_tracing_motion_blur` | Windows |
| [141_RayLibrary](../../141_RayLibrary/README.md) | 光追库的稳定着色器组句柄 | `EXT_pipeline_library_group_handles` | Windows |
| [142_OpacityMap](../../142_OpacityMap/README.md) | 二态透明度微映射 | `VK_KHR_opacity_micromap` | Windows |
| [143_AccelerationSizes](../../143_AccelerationSizes/README.md) | 三角形簇与分区加速结构的内存需求 | `NV_cluster_acceleration_structure / partitioned AS` | Windows |

## 视频、光流与解压

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [144_VideoDecode](../../144_VideoDecode/README.md) | 四种视频解码会话 | `KHR_video_decode_queue / inline parameters` | Windows |
| [145_VideoEncode](../../145_VideoEncode/README.md) | 三种视频编码会话与质量等级 | `KHR_video_encode_queue / quality levels` | Windows |
| [146_VideoRoundTrip](../../146_VideoRoundTrip/README.md) | H.264 单帧编码、解码与误差图 | `Vulkan Video / H.264 encode and decode` | Windows |
| [147_OpticalFlow](../../147_OpticalFlow/README.md) | 用光流硬件估计位移 | `NV_optical_flow / signed 10.5 vectors` | Windows |
| [148_GDeflate](../../148_GDeflate/README.md) | GPU 解压与间接命令 | `EXT_memory_decompression / NV_memory_decompression` | Windows |

## 移动端、驱动与调试

| 工程与说明 | 主题 | 主要接口 | 平台 |
|---|---|---|---|
| [149_SurfaceQuery](../../149_SurfaceQuery/README.md) | 窗口与无窗口呈现能力 | `EXT_surface_maintenance1 / present fence` | Windows · Android |
| [150_DensityOffset](../../150_DensityOffset/README.md) | 移动片段密度图的高精度区域 | `QCOM_fragment_density_map_offset` | Windows · Android |
| [151_IndirectCompute](../../151_IndirectCompute/README.md) | 间接计算、复制与进度标记 | `NV_device_generated_commands_compute / AMD markers` | Windows |
| [152_CudaLaunch](../../152_CudaLaunch/README.md) | 从 Vulkan 调度 PTX 内核 | `NV_cuda_kernel_launch / NVX_binary_import` | Windows |
| [153_DriverInterop](../../153_DriverInterop/README.md) | 指定驱动枚举与外部计算队列 | `LUNARG_direct_driver_loading / NV_external_compute_queue` | Windows |
| [154_FragmentBounds](../../154_FragmentBounds/README.md) | 片段测试、浮点极值与帧边界 | `AMD fragment tests / EXT atomic float2` | Windows |
| [155_LayerSettings](../../155_LayerSettings/README.md) | 按实例配置验证层与调试消息 | `VK_EXT_layer_settings / debug utils` | Windows |
