# VulkanDemos

[原有 1–72 号](examples/README.md) · [73–155 号图文教程](examples/common/modern/README.md) · [现代示例图集](#现代示例图集) · [Vulkan 特性逐项对照](document/VULKAN_FEATURES.md) · [Windows 构建与校验](document/BUILD_Windows.md) · [Android 构建与真机校验](document/BUILD_Android.md) · [着色器编译工具](tools/compile_shaders.py) · [码云镜像](https://gitee.com/BobLChen/VulkanDemos)

第一次运行可以从 [1 号 ImGui 窗口](examples/1_HelloIMGUI/README.md) 和 [2 号三角形](examples/2_Triangle/README.md) 开始。3 至 8 号逐步引入公共框架。后续示例按主题覆盖模型与材质、离屏渲染、阴影、动画、计算、光线追踪和网格简化。

Windows 共 155 个示例。新增的 83 个项目覆盖 Vulkan 1.3、1.4 和多种厂商扩展。推荐从 [73 号动态渲染](examples/73_DynamicRendering/README.md) 开始。可在 [105 号能力地图](examples/105_FeatureAtlas/README.md) 中按扩展名搜索 279 条版本差异，区分核心版本、设备枚举和可查询的功能位。39 项 Vulkan 1.3 与 1.4 核心提升均有相关示例。181 项链接使用相关接口的代码，另 98 项提供能力查询与离线依赖实验。

## 快速开始

下面的命令适用于安装了 Visual Studio 2022、CMake 和 Vulkan SDK 的 Windows x64 环境。在 Android Studio 中打开 [Android](Android) 目录即可构建包含 96 个示例的应用，其中 24 个来自新增项目。其他系统可参考 [Ubuntu](document/BUILD_Ubuntu.md)、[macOS](document/BUILD_MacOS.md) 和 [iOS](document/BUILD_IOS.md) 说明。

```powershell
git clone https://github.com/BobLChen/VulkanDemos.git
cd VulkanDemos
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -T host=x64
cmake --build build --config Release --parallel 12
.\build\examples\Release\2_Triangle.exe
```

工程要求 CMake 3.14 或更高版本。Windows 原有示例使用 C++11，常规示例使用 Vulkan 1.1。73 号起使用 C++17 和 Vulkan SDK 1.4.370 或更新的头文件，运行需要 Vulkan 1.3 或 1.4 及各例要求的功能。只编译原有项目可在配置时加 `-DVULKAN_MODERN=OFF`。62 至 68 号依赖 `VK_NV_ray_tracing`，71 号需要 NVIDIA 的 SM 内建变量扩展。使用验证脚本前请确认 SDK 的 `Bin` 目录已加入当前终端的 `PATH`。

```powershell
python tools/validate_examples.py --only 1 2 --frames 12 --capture
python tools/compile_shaders.py
python tools/validate_examples.py --only 73 74 105 --rebuilt --exercise --capture --frames 7
```

## English

The [original 72 examples](examples/README.md) and [83 modern lessons](examples/common/modern/README.md) cover 155 Windows targets. Android includes 96 of them. Modern targets require C++17, Vulkan SDK headers 1.4.370 or newer and a device with the required Vulkan 1.3 or 1.4 features. Use `-DVULKAN_MODERN=OFF` to build only the original targets. The commands above configure a Visual Studio 2022 x64 build and start the triangle. Run the validation scripts from the repository root. GPU-assisted validation requires Vulkan 1.2 and the corresponding validation layer features. Samples 62–68 and 71 require NVIDIA-specific extensions.

## 示例与原始预览 / Examples

点击标题即可查看当前代码导读和检查步骤。下方保留项目原有的预览与博客链接。

### [1_HelloIMGUI](examples/1_HelloIMGUI/README.md)

### [2_Triangle](examples/2_Triangle/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/07/28/2_Triangle/)
![2_Triangle](preview/2_Triangle.jpg)

### [3_DemoBase](examples/3_DemoBase/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/01/3_DemoBase/)

### [4_OptimizeBuffer](examples/4_OptimizeBuffer/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/01/4_OptimizeBuffer/)

### [5_OptimizeCommandBuffer](examples/5_OptimizeCommandBuffer/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/01/5_OptimizeCommandBuffer/)

### [6_ImageGUI](examples/6_ImageGUI/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/01/6_ImageGUI/)
![6_ImageGUI](preview/6_ImageGUI.jpg)

### [7_UniformBuffer](examples/7_UniformBuffer/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/02/7_UniformBuffer/)
![7_UniformBuffer](preview/7_UniformBuffer.jpg)

### [8_OptimizeVertexIndexBuffer](examples/8_OptimizeVertexIndexBuffer/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/02/8_OptimizeVertexIndexBuffer/)

### [9_LoadMesh](examples/9_LoadMesh/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/02/9_LoadMesh/)
![9_LoadMesh](preview/9_LoadMesh.jpg)

### [10_Pipelines](examples/10_Pipelines/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/02/10_Pipelines/)
![10_Pipelines](preview/10_Pipelines.jpg)

### [11_Texture](examples/11_Texture/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/02/11_Texture/)
![11_Texture](preview/11_Texture.jpg)

### [12_PushConstants](examples/12_PushConstants/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/12/12_PushConstants/#more)
![12_PushConstants](preview/12_PushConstants.jpg)

### [13_DynamicUniformBuffer](examples/13_DynamicUniformBuffer/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/15/13_DynamicUniformBuffer/#more)
![13_DynamicUniformBuffer](preview/13_DynamicUniformBuffer.jpg)

### [14_TextureArray](examples/14_TextureArray/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/19/14_TextureArray/#more)
![14_TextureArray](preview/14_TextureArray.jpg)

### [15_Texture3D](examples/15_Texture3D/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/23/15_Texture3D/#more)
![15_Texture3D](preview/15_Texture3D.jpg)

### [16_OptimizeShaderAndLayout](examples/16_OptimizeShaderAndLayout/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/08/27/16_OptimizeShaderAndLayout/#more)

### [17_InputAttachments](examples/17_InputAttachments/README.md)
![17_InputAttachments](preview/17_InputAttachments.jpg)

### [18_DeferredShading](examples/18_DeferredShading/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/09/09/18_DeferredShading/#more)
- Albedo:VK_FORMAT_R8G8B8A8_UNORM
- Normal:VK_FORMAT_R16G16B16A16_SFLOAT
- Position:VK_FORMAT_R16G16B16A16_SFLOAT
![18_DeferredShading](preview/18_DeferredShading.jpg)

### [19_OptimizeDeferredShading](examples/19_OptimizeDeferredShading/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/09/14/19_OptimizeDeferredShading/#more)
- Albedo: VK_FORMAT_R8G8B8A8_UNORM
- Normal: VK_FORMAT_R8G8B8A8_UNORM
- Position: Reconstructing world space position from depth buffer
![19_OptimizeDeferredShading](preview/19_OptimizeDeferredShading_1.jpg)

### [20_Material](examples/20_Material/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/09/20/20_Material/#more)

### [21_Stencil](examples/21_Stencil/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/09/27/21_Stencil/#more)
![21_Stencil](preview/21_Stencil.jpg)

### [22_RenderTarget](examples/22_RenderTarget/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/10/05/22_RenderTarget/#more)
![22_RenderTarget](preview/22_RenderTarget.gif)

### [23_OptimizeRenderTarget](examples/23_OptimizeRenderTarget/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/10/13/23_OptimizeRenderTarget/#more)

### [24_EdgeDetect](examples/24_EdgeDetect/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/10/19/24_NormalEdge/#more)
![24_EdgeDetect](preview/24_NormalEdge.jpg)

### [25_Bloom](examples/25_Bloom/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/10/26/25_Bloom/#more)
![25_Bloom](preview/25_Bloom.jpg)

### [26_SkeletonMatrix4x4](examples/26_SkeletonMatrix4x4/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/11/06/26_Skeleton/#more)
![26_Skeleton](preview/26_Skeleton.gif)

### [27_SkeletonPackIndexWeight](examples/27_SkeletonPackIndexWeight/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/11/13/27_SkeletonPackIndexWeight/#more)
- Pack 4 bone index(uint32) to 1 UInt32
- Pack 4 bone weight(float) to 2 UInt32
Reduce 5 float per vertex

### [28_SkeletonQuat](examples/28_SkeletonQuat/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/11/29/28_SkeletonQuat/#more)
- Dual quat animation, reduce 8 float per bone. From matrix4x4 to 2 vector.
![28_SkeletonDualQuat](preview/28_SkeletonDualQuat.gif)

### [29_SkinInTexture](examples/29_SkinInTexture/README.md)
[博客地址](http://xiaopengyou.fun/public/2019/12/12/29_SkinInTexture/#more)
- Store skeleton datas in texture and used in vertex shader.

### [30_SkinInstance](examples/30_SkinInstance/README.md)
![30_InstanceSkin](preview/32_SkinInstance.gif)

### [31_MSAA](examples/31_MSAA/README.md)
![31_MSAA](preview/29_MSAA.gif)

### [32_FXAA](examples/32_FXAA/README.md)
![32_FXAA](preview/30_FXAA.gif)

### [33_InstanceDraw](examples/33_InstanceDraw/README.md)
![33_InstanceDraw](preview/33_InstanceDraw.jpg)

### [34_SimpleShadow](examples/34_SimpleShadow/README.md)
![34_SimpleShadow](preview/34_SimpleShadow.jpg)

### [35_PCFShadow](examples/35_PCFShadow/README.md)
![35_PCFShadow](preview/35_PCFShadow.jpg)

### [36_OmniShadow](examples/36_OmniShadow/README.md)
![36_OmniShadow](preview/36_OmniShadow.jpg)

### [37_CascadedShadow](examples/37_CascadedShadow/README.md)
![37_CascadedShadow](preview/37_CascadedShadow.gif)

### [38_IndirectDraw](examples/38_IndirectDraw/README.md)
![38_IndirectDraw](preview/38_IndirectDraw.jpg)

### [39_OcclusionQueries](examples/39_OcclusionQueries/README.md)
![39_OcclusionQueries](preview/39_GpuQuery.gif)

### [40_QueryStatistics](examples/40_QueryStatistics/README.md)
![40_QueryStatistics](preview/40_QueryStatistics.jpg)

### [41_ComputeShader](examples/41_ComputeShader/README.md)
![41_ComputeShader](preview/41_ComputeShader.gif)

### [42_OptimizeComputeShader](examples/42_OptimizeComputeShader/README.md)

### [43_ComputeParticles](examples/43_ComputeParticles/README.md)
![43_ComputeParticles](preview/43_ComputeParticles.jpg)

### [44_ComputeRaytracing](examples/44_ComputeRaytracing/README.md)
![44_ComputeRaytracing](preview/44_ComputeRaytracing.png)

### [45_ComputeFrustum](examples/45_ComputeFrustum/README.md)
![45_ComputeFrustum](preview/45_ComputeFrustum.jpg)

### [46_GeometryHouse](examples/46_GeometryHouse/README.md)
![46_GeometryHouse](preview/46_GeometryHouse.jpg)

### [47_DebugNormal](examples/47_DebugNormal/README.md)
![47_DebugNormal](preview/47_DebugNormal.jpg)

### [48_GeometryOmniShadow](examples/48_GeometryOmniShadow/README.md)
![48_GeometryOmniShadow](preview/36_OmniShadow.jpg)

### [49_SimpleTessellation](examples/49_SimpleTessellation/README.md)
![49_SimpleTessellation](preview/49_SimpleTessellation.jpg)

### [50_PNTessellation](examples/50_PNTessellation/README.md)
![50_PNTessellation](preview/50_PNTessellation.gif)

### [51_Pick](examples/51_Pick/README.md)
![51_Pick](preview/51_Pick.gif)

### [52_HDRPipeline](examples/52_HDRPipeline/README.md)
![52_HDRPipeline](preview/52_HDRPipelines.gif)

### [53_SSAO](examples/53_SSAO/README.md)
![53_SSAO](preview/53_SSAO.gif)

### [54_ThreadedRendering](examples/54_ThreadedRendering/README.md)
![54_ThreadedRendering](preview/54_ThreadedRendering.gif)

### [55_PBR_DirectLighting](examples/55_PBR_DirectLighting/README.md)
![55_PBR_DirectLighting](preview/55_PBR_DirectLighting.jpg)

### [56_PBR_IBL](examples/56_PBR_IBL/README.md)
![56_PBR_IBL](preview/56_PBR_IBL.jpg)

### [57_GodRay](examples/57_GodRay/README.md)
![57_GodRay](preview/57_GodRay.jpg)

### [58_Imposter](examples/58_Imposter/README.md)
![58_Imposter](preview/58_Imposter.gif)

### [59_MotionBlur](examples/59_MotionBlur/README.md)
![59_MotionBlur](preview/59_MotionBlur.gif)

### [60_DepthPeeling](examples/60_DepthPeeling/README.md)
![60_DepthPeeling](preview/60_DepthPeeling.png)

### [61_CPURayTracing](examples/61_CPURayTracing/README.md)
![61_CPURayTracing](preview/61_CPURayTracing.png)

### [62_RTXRayTracingBasic](examples/62_RTXRayTracingBasic/README.md)
![62_RTXRayTracingBasic](preview/62_RTXRayTracingBasic.png)

### [63_RTXRayTracingMesh](examples/63_RTXRayTracingMesh/README.md)
![63_RTXRayTracingMesh](preview/63_RTXRayTracingMesh.png)

### [64_RTXRayTracingSimple](examples/64_RTXRayTracingSimple/README.md)
![64_RTXRayTracingSimple](preview/64_RTXRayTracingSimple.png)

### [65_RTXRayTracingReflection](examples/65_RTXRayTracingReflection/README.md)
![65_RTXRayTracingReflection](preview/65_RTXRayTracingReflection.png)

### [66_RTXRayTracingHitGroup](examples/66_RTXRayTracingHitGroup/README.md)
![66_RTXRayTracingHitGroup](preview/66_RTXRayTracingHitGroup.png)

### [67_RTXRayTracingMonteCarlo](examples/67_RTXRayTracingMonteCarlo/README.md)
![67_RTXRayTracingMonteCarlo](preview/67_RTXRayTracingMonteCarlo.png)

### [68_RTXPathTracing](examples/68_RTXPathTracing/README.md)
![68_RTXPathTracing](preview/68_RTXPathTracing.png)

### [69_TileBasedForwardRendering](examples/69_TileBasedForwardRendering/README.md)
![69_TileBasedForwardRendering](preview/69_TileBasedForwardRendering.jpg)

### [70_SDFFont](examples/70_SDFFont/README.md)
![70_SDFFont](preview/70_SDFFont.gif)

### [71_ShuffleIntrinsics](examples/71_ShuffleIntrinsics/README.md)
![71_ShuffleIntrinsics](preview/71_ShuffleIntrinsics.gif)

### [72_MeshLOD](examples/72_MeshLOD/README.md)
![72_MeshLOD](preview/72_MeshLOD.gif)

## 现代示例图集

展开一个主题，点击截图进入图文教程。每篇都附有分步源码、对照实验和排查方法。[按接口和平台查找](examples/common/modern/README.md) · [浏览全部原图](preview)

83 张主图来自 Windows。标注 Android 的 24 篇另有真机截图。其中 [109 号](examples/109_BoxFilter/README.md) 和 [150 号](examples/150_DensityOffset/README.md) 的桌面图展示参考结果。102、111、142 号还可展开查看早期接口的画面。

<details>
<summary>73–81　绘制、同步与 GPU 驱动渲染（9 篇）</summary>

| [![73_DynamicRendering](preview/73_DynamicRendering.png)](examples/73_DynamicRendering/README.md)<br>[73 · 动态渲染与多视口构图](examples/73_DynamicRendering/README.md)<br>[Android 真机](preview/73_DynamicRendering_Android.png) | [![74_TimelineSubmission](preview/74_TimelineSubmission.png)](examples/74_TimelineSubmission/README.md)<br>[74 · 时间线信号量与同步 2](examples/74_TimelineSubmission/README.md)<br>[Android 真机](preview/74_TimelineSubmission_Android.png) | [![75_BufferDeviceAddress](preview/75_BufferDeviceAddress.png)](examples/75_BufferDeviceAddress/README.md)<br>[75 · 按设备地址遍历 GPU 粒子链](examples/75_BufferDeviceAddress/README.md)<br>[Android 真机](preview/75_BufferDeviceAddress_Android.png) |
|:---:|:---:|:---:|
| [![76_BindlessMaterials](preview/76_BindlessMaterials.png)](examples/76_BindlessMaterials/README.md)<br>[76 · 可变长度描述符数组与非一致索引](examples/76_BindlessMaterials/README.md)<br>[Android 真机](preview/76_BindlessMaterials_Android.png) | [![77_IndirectCount](preview/77_IndirectCount.png)](examples/77_IndirectCount/README.md)<br>[77 · GPU 剔除与间接绘制计数](examples/77_IndirectCount/README.md)<br>[Android 真机](preview/77_IndirectCount_Android.png) | [![78_DynamicVertex](preview/78_DynamicVertex.png)](examples/78_DynamicVertex/README.md)<br>[78 · 动态顶点输入与光栅状态](examples/78_DynamicVertex/README.md)<br>[Android 真机](preview/78_DynamicVertex_Android.png) |
| [![79_MeshShading](preview/79_MeshShading.png)](examples/79_MeshShading/README.md)<br>[79 · 任务着色器与网格簇剔除](examples/79_MeshShading/README.md) | [![80_Barycentrics](preview/80_Barycentrics.png)](examples/80_Barycentrics/README.md)<br>[80 · 片元重心坐标与解析线框](examples/80_Barycentrics/README.md) | [![81_ShadingRate](preview/81_ShadingRate.png)](examples/81_ShadingRate/README.md)<br>[81 · 可变片元着色率](examples/81_ShadingRate/README.md)<br>[Android 真机](preview/81_ShadingRate_Android.png) |

</details>

<details>
<summary>82–88　着色器、管线与资源更新（7 篇）</summary>

| [![82_ShaderObjects](preview/82_ShaderObjects.png)](examples/82_ShaderObjects/README.md)<br>[82 · 着色器对象与二进制重用](examples/82_ShaderObjects/README.md) | [![83_DescriptorBuffer](preview/83_DescriptorBuffer.png)](examples/83_DescriptorBuffer/README.md)<br>[83 · 在显存中直接写入描述符](examples/83_DescriptorBuffer/README.md) |
|:---:|:---:|
| [![84_PipelineLibraries](preview/84_PipelineLibraries.png)](examples/84_PipelineLibraries/README.md)<br>[84 · 图形管线库分段编译与链接](examples/84_PipelineLibraries/README.md) | [![85_LocalRead](preview/85_LocalRead.png)](examples/85_LocalRead/README.md)<br>[85 · 动态渲染内的局部读取](examples/85_LocalRead/README.md) |
| [![86_HostImageCopy](preview/86_HostImageCopy.png)](examples/86_HostImageCopy/README.md)<br>[86 · 主机与最优平铺图像直接拷贝](examples/86_HostImageCopy/README.md) | [![87_PushDescriptors](preview/87_PushDescriptors.png)](examples/87_PushDescriptors/README.md)<br>[87 · 推送描述符和维护扩展 6](examples/87_PushDescriptors/README.md)<br>[Android 真机](preview/87_PushDescriptors_Android.png) |
| [![88_InlineUniform](preview/88_InlineUniform.png)](examples/88_InlineUniform/README.md)<br>[88 · 内联常量块与模板更新](examples/88_InlineUniform/README.md)<br>[Android 真机](preview/88_InlineUniform_Android.png) |   |

</details>

<details>
<summary>89–99　着色语言、格式与管线反馈（11 篇）</summary>

| [![89_SubgroupRotate](preview/89_SubgroupRotate.png)](examples/89_SubgroupRotate/README.md)<br>[89 · 子组循环移位与簇内交换](examples/89_SubgroupRotate/README.md) | [![90_IntegerDot](preview/90_IntegerDot.png)](examples/90_IntegerDot/README.md)<br>[90 · 整数点积与四通道打包运算](examples/90_IntegerDot/README.md)<br>[Android 真机](preview/90_IntegerDot_Android.png) | [![91_WorkgroupMemory](preview/91_WorkgroupMemory.png)](examples/91_WorkgroupMemory/README.md)<br>[91 · 工作组共享内存清零与子组归约](examples/91_WorkgroupMemory/README.md)<br>[Android 真机](preview/91_WorkgroupMemory_Android.png) |
|:---:|:---:|:---:|
| [![92_HelperInvocations](preview/92_HelperInvocations.png)](examples/92_HelperInvocations/README.md)<br>[92 · 片元降级与终止](examples/92_HelperInvocations/README.md)<br>[Android 真机](preview/92_HelperInvocations_Android.png) | [![93_IndexedLines](preview/93_IndexedLines.png)](examples/93_IndexedLines/README.md)<br>[93 · 八位索引、实例分频与线段光栅化](examples/93_IndexedLines/README.md)<br>[Android 真机](preview/93_IndexedLines_Android.png) | [![94_PipelineFeedback](preview/94_PipelineFeedback.png)](examples/94_PipelineFeedback/README.md)<br>[94 · 管线编译反馈、工具及私有数据](examples/94_PipelineFeedback/README.md)<br>[Android 真机](preview/94_PipelineFeedback_Android.png) |
| [![95_PipelineBinary](preview/95_PipelineBinary.png)](examples/95_PipelineBinary/README.md)<br>[95 · 捕获、导出和重建管线二进制](examples/95_PipelineBinary/README.md) | [![96_RobustDescriptors](preview/96_RobustDescriptors.png)](examples/96_RobustDescriptors/README.md)<br>[96 · 空描述符与逐管线鲁棒性](examples/96_RobustDescriptors/README.md) | [![97_TextureFormats](preview/97_TextureFormats.png)](examples/97_TextureFormats/README.md)<br>[97 · 低位宽纹理与 HDR 块压缩](examples/97_TextureFormats/README.md)<br>[Android 真机](preview/97_TextureFormats_Android.png) |
| [![98_PlanarColor](preview/98_PlanarColor.png)](examples/98_PlanarColor/README.md)<br>[98 · 双平面 4:4:4 色彩转换](examples/98_PlanarColor/README.md) | [![99_FloatControls](preview/99_FloatControls.png)](examples/99_FloatControls/README.md)<br>[99 · 浮点运算约束与分支提示](examples/99_FloatControls/README.md) |   |

</details>

<details>
<summary>100–105　光线、时间与能力查询（6 篇）</summary>

| [![100_RayQueries](preview/100_RayQueries.png)](examples/100_RayQueries/README.md)<br>[100 · 光线查询与实例级阴影](examples/100_RayQueries/README.md)<br>[Android 真机](preview/100_RayQueries_Android.png) | [![101_TracePipeline](preview/101_TracePipeline.png)](examples/101_TracePipeline/README.md)<br>[101 · 光追管线、着色器绑定表与位置获取](examples/101_TracePipeline/README.md) | [![102_InvocationReorder](preview/102_InvocationReorder.png)](examples/102_InvocationReorder/README.md)<br>[102 · 光追命中对象与调用重排](examples/102_InvocationReorder/README.md) |
|:---:|:---:|:---:|
| [![103_TexelAlignment](preview/103_TexelAlignment.png)](examples/103_TexelAlignment/README.md)<br>[103 · 纹素缓冲区对齐和非语义调试信息](examples/103_TexelAlignment/README.md)<br>[Android 真机](preview/103_TexelAlignment_Android.png) | [![104_QueueTiming](preview/104_QueueTiming.png)](examples/104_QueueTiming/README.md)<br>[104 · 队列优先级查询与校准时间戳](examples/104_QueueTiming/README.md) | [![105_FeatureAtlas](preview/105_FeatureAtlas.png)](examples/105_FeatureAtlas/README.md)<br>[105 · Vulkan 版本差异与实时能力地图](examples/105_FeatureAtlas/README.md)<br>[Android 真机](preview/105_FeatureAtlas_Android.png) |

</details>

<details>
<summary>106–114　光栅状态与命令录制（9 篇）</summary>

| [![106_ClipVolumes](preview/106_ClipVolumes.png)](examples/106_ClipVolumes/README.md)<br>[106 · 深度裁剪空间和独立钳制](examples/106_ClipVolumes/README.md)<br>[Android 真机](preview/106_ClipVolumes_Android.png) | [![107_MinimumLod](preview/107_MinimumLod.png)](examples/107_MinimumLod/README.md)<br>[107 · 最小纹理层级与边框分量映射](examples/107_MinimumLod/README.md)<br>[Android 真机](preview/107_MinimumLod_Android.png) | [![108_SubgroupFlow](preview/108_SubgroupFlow.png)](examples/108_SubgroupFlow/README.md)<br>[108 · 子组内统一控制流与活跃线程](examples/108_SubgroupFlow/README.md)<br>[Android 真机](preview/108_SubgroupFlow_Android.png) |
|:---:|:---:|:---:|
| [![109_BoxFilter](preview/109_BoxFilter.png)](examples/109_BoxFilter/README.md)<br>[109 · 高通图像滤波与实际图块尺寸](examples/109_BoxFilter/README.md)<br>[Android 真机](preview/109_BoxFilter_Android.png) | [![110_MultiDraw](preview/110_MultiDraw.png)](examples/110_MultiDraw/README.md)<br>[110 · 一次提交多组绘制与实际图元计数](examples/110_MultiDraw/README.md) | [![111_DepthRange](preview/111_DepthRange.png)](examples/111_DepthRange/README.md)<br>[111 · 深度钳制区间、偏移单位与可见性](examples/111_DepthRange/README.md) |
| [![112_NestedCommands](preview/112_NestedCommands.png)](examples/112_NestedCommands/README.md)<br>[112 · 次级命令嵌套和混合渲染](examples/112_NestedCommands/README.md) | [![113_GeneratedCommands](preview/113_GeneratedCommands.png)](examples/113_GeneratedCommands/README.md)<br>[113 · 设备生成的计算命令序列](examples/113_GeneratedCommands/README.md) | [![114_AddressCommands](preview/114_AddressCommands.png)](examples/114_AddressCommands/README.md)<br>[114 · 按设备地址复制、间接复制与调度](examples/114_AddressCommands/README.md) |

</details>

<details>
<summary>115–124　并行计算、精度与资源布局（10 篇）</summary>

| [![115_CooperativeMatrix](preview/115_CooperativeMatrix.png)](examples/115_CooperativeMatrix/README.md)<br>[115 · 子组协作矩阵乘加与逐元素校验](examples/115_CooperativeMatrix/README.md) | [![116_ComputeDerivatives](preview/116_ComputeDerivatives.png)](examples/116_ComputeDerivatives/README.md)<br>[116 · 计算着色器的空间导数](examples/116_ComputeDerivatives/README.md) |
|:---:|:---:|
| [![117_QuadControl](preview/117_QuadControl.png)](examples/117_QuadControl/README.md)<br>[117 · 四线程组投票与强制控制流汇合](examples/117_QuadControl/README.md) | [![118_SplitBarrier](preview/118_SplitBarrier.png)](examples/118_SplitBarrier/README.md)<br>[118 · 分离式屏障与子组分区归约](examples/118_SplitBarrier/README.md) |
| [![119_LongVectors](preview/119_LongVectors.png)](examples/119_LongVectors/README.md)<br>[119 · 长向量、复制构造和融合乘加](examples/119_LongVectors/README.md) | [![120_DescriptorHeap](preview/120_DescriptorHeap.png)](examples/120_DescriptorHeap/README.md)<br>[120 · 描述符堆与按索引推送数据](examples/120_DescriptorHeap/README.md) |
| [![121_Precision](preview/121_Precision.png)](examples/121_Precision/README.md)<br>[121 · FP8 与 BF16 精度和量化误差](examples/121_Precision/README.md) | [![122_MutableDescriptors](preview/122_MutableDescriptors.png)](examples/122_MutableDescriptors/README.md)<br>[122 · 可变描述符、运行时常量数组与64位索引](examples/122_MutableDescriptors/README.md) |
| [![123_PageableMemory](preview/123_PageableMemory.png)](examples/123_PageableMemory/README.md)<br>[123 · 设备分配清零与显存驻留优先级](examples/123_PageableMemory/README.md) | [![124_VolumeViews](preview/124_VolumeViews.png)](examples/124_VolumeViews/README.md)<br>[124 · 三维图像切片视图与通用布局](examples/124_VolumeViews/README.md) |

</details>

<details>
<summary>125–135　呈现、附件、队列与诊断（11 篇）</summary>

| [![125_PresentWait](preview/125_PresentWait.png)](examples/125_PresentWait/README.md)<br>[125 · 呈现编号、等待和逐帧围栏](examples/125_PresentWait/README.md) | [![126_PresentModes](preview/126_PresentModes.png)](examples/126_PresentModes/README.md)<br>[126 · 动态呈现模式与刷新间隔查询](examples/126_PresentModes/README.md) | [![127_LatencyMarkers](preview/127_LatencyMarkers.png)](examples/127_LatencyMarkers/README.md)<br>[127 · 低延迟标记与呈现节奏](examples/127_LatencyMarkers/README.md) |
|:---:|:---:|:---:|
| [![128_AttachmentFeedback](preview/128_AttachmentFeedback.png)](examples/128_AttachmentFeedback/README.md)<br>[128 · 在同一颜色附件上读写](examples/128_AttachmentFeedback/README.md) | [![129_CustomResolve](preview/129_CustomResolve.png)](examples/129_CustomResolve/README.md)<br>[129 · 自定义多重采样解析](examples/129_CustomResolve/README.md) | [![130_VertexCompatibility](preview/130_VertexCompatibility.png)](examples/130_VertexCompatibility/README.md)<br>[130 · 非对齐顶点和自定义重启索引](examples/130_VertexCompatibility/README.md) |
| [![131_DiscardRegions](preview/131_DiscardRegions.png)](examples/131_DiscardRegions/README.md)<br>[131 · 丢弃矩形与反向裁剪](examples/131_DiscardRegions/README.md) | [![132_CubeSeams](preview/132_CubeSeams.png)](examples/132_CubeSeams/README.md)<br>[132 · 立方体贴图接缝](examples/132_CubeSeams/README.md) | [![133_DepthTransfer](preview/133_DepthTransfer.png)](examples/133_DepthTransfer/README.md)<br>[133 · 线性颜色附件复制到深度图](examples/133_DepthTransfer/README.md) |
| [![134_QueueThreads](preview/134_QueueThreads.png)](examples/134_QueueThreads/README.md)<br>[134 · 多线程提交到同一队列](examples/134_QueueThreads/README.md) | [![135_DeviceDiagnostics](preview/135_DeviceDiagnostics.png)](examples/135_DeviceDiagnostics/README.md)<br>[135 · 显存绑定、检查点和故障轮询](examples/135_DeviceDiagnostics/README.md) |   |

</details>

<details>
<summary>136–143　向量、矩阵与光追进阶（8 篇）</summary>

| [![136_AtomicVectors](preview/136_AtomicVectors.png)](examples/136_AtomicVectors/README.md)<br>[136 · 半精度向量原子操作与计算优先级](examples/136_AtomicVectors/README.md) | [![137_ConstantData](preview/137_ConstantData.png)](examples/137_ConstantData/README.md)<br>[137 · SPIR-V 常量数据与字节寻址](examples/137_ConstantData/README.md) | [![138_CooperativeVector](preview/138_CooperativeVector.png)](examples/138_CooperativeVector/README.md)<br>[138 · 协作向量矩阵乘法](examples/138_CooperativeVector/README.md) |
|:---:|:---:|:---:|
| [![139_TensorDecode](preview/139_TensorDecode.png)](examples/139_TensorDecode/README.md)<br>[139 · 张量块解码与协作矩阵归约](examples/139_TensorDecode/README.md) | [![140_MotionBlur](preview/140_MotionBlur.png)](examples/140_MotionBlur/README.md)<br>[140 · 快门采样与带时间的射线](examples/140_MotionBlur/README.md) | [![141_RayLibrary](preview/141_RayLibrary.png)](examples/141_RayLibrary/README.md)<br>[141 · 光追库的稳定着色器组句柄](examples/141_RayLibrary/README.md) |
| [![142_OpacityMap](preview/142_OpacityMap.png)](examples/142_OpacityMap/README.md)<br>[142 · 二态透明度微映射](examples/142_OpacityMap/README.md) | [![143_AccelerationSizes](preview/143_AccelerationSizes.png)](examples/143_AccelerationSizes/README.md)<br>[143 · 三角形簇与分区加速结构的内存需求](examples/143_AccelerationSizes/README.md) |   |

</details>

<details>
<summary>144–148　视频、光流与解压（5 篇）</summary>

| [![144_VideoDecode](preview/144_VideoDecode.png)](examples/144_VideoDecode/README.md)<br>[144 · 四种视频解码会话](examples/144_VideoDecode/README.md) | [![145_VideoEncode](preview/145_VideoEncode.png)](examples/145_VideoEncode/README.md)<br>[145 · 三种视频编码会话与质量等级](examples/145_VideoEncode/README.md) | [![146_VideoRoundTrip](preview/146_VideoRoundTrip.png)](examples/146_VideoRoundTrip/README.md)<br>[146 · H.264 单帧编码、解码与误差图](examples/146_VideoRoundTrip/README.md) |
|:---:|:---:|:---:|
| [![147_OpticalFlow](preview/147_OpticalFlow.png)](examples/147_OpticalFlow/README.md)<br>[147 · 用光流硬件估计位移](examples/147_OpticalFlow/README.md) | [![148_GDeflate](preview/148_GDeflate.png)](examples/148_GDeflate/README.md)<br>[148 · GPU 解压与间接命令](examples/148_GDeflate/README.md) |   |

</details>

<details>
<summary>149–155　移动端、驱动与调试（7 篇）</summary>

| [![149_SurfaceQuery](preview/149_SurfaceQuery.png)](examples/149_SurfaceQuery/README.md)<br>[149 · 窗口与无窗口呈现能力](examples/149_SurfaceQuery/README.md)<br>[Android 真机](preview/149_SurfaceQuery_Android.png) | [![150_DensityOffset](preview/150_DensityOffset.png)](examples/150_DensityOffset/README.md)<br>[150 · 移动片段密度图的高精度区域](examples/150_DensityOffset/README.md)<br>[Android 真机](preview/150_DensityOffset_Android.png) |
|:---:|:---:|
| [![151_IndirectCompute](preview/151_IndirectCompute.png)](examples/151_IndirectCompute/README.md)<br>[151 · 间接计算、复制与进度标记](examples/151_IndirectCompute/README.md) | [![152_CudaLaunch](preview/152_CudaLaunch.png)](examples/152_CudaLaunch/README.md)<br>[152 · 从 Vulkan 调度 PTX 内核](examples/152_CudaLaunch/README.md) |
| [![153_DriverInterop](preview/153_DriverInterop.png)](examples/153_DriverInterop/README.md)<br>[153 · 指定驱动枚举与外部计算队列](examples/153_DriverInterop/README.md) | [![154_FragmentBounds](preview/154_FragmentBounds.png)](examples/154_FragmentBounds/README.md)<br>[154 · 片段测试、浮点极值与帧边界](examples/154_FragmentBounds/README.md) |
| [![155_LayerSettings](preview/155_LayerSettings.png)](examples/155_LayerSettings/README.md)<br>[155 · 按实例配置验证层与调试消息](examples/155_LayerSettings/README.md) |   |

</details>
