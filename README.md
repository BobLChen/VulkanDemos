# VulkanDemos

[原有 1–72 号](examples/README.md) · [新增 73–155 号](examples/common/modern/README.md) · [Vulkan 特性逐项对照](document/VULKAN_FEATURES.md) · [Windows 构建与校验](document/BUILD_Windows.md) · [Android 构建与真机校验](document/BUILD_Android.md) · [着色器编译工具](tools/compile_shaders.py) · [码云镜像](https://gitee.com/BobLChen/VulkanDemos)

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
