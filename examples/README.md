# Vulkan 示例导航

本页列出 1–72 号。继续阅读 [73–155 号现代 Vulkan 示例](common/modern/README.md)，或按 [扩展名与核心版本](../document/VULKAN_FEATURES.md) 查找对应程序。

按编号阅读可以看到从手动创建 Vulkan 对象到使用引擎封装的变化。每个条目都有原理、分步源码、对照实验与排查方法。点击教程里的源码行号可以跳到对应实现。

| [![10_Pipelines](../preview/10_Pipelines.png)](10_Pipelines/README.md) | [![57_GodRay](../preview/57_GodRay.png)](57_GodRay/README.md) | [![72_MeshLOD](../preview/72_MeshLOD.png)](72_MeshLOD/README.md) |
| :---: | :---: | :---: |
| [10 · 同一网格的三条图形管线](10_Pipelines/README.md) | [57 · 径向散射光束](57_GodRay/README.md) | [72 · 网格简化与细节层级](72_MeshLOD/README.md) |

## 怎样对照两端画面

教程先展示 Windows 主图，展开下方的 Android 区域可查看手机截图。两端都使用验证程序回读的渲染图像。主图来自 GeForce RTX 4080，手机图来自 Adreno 740。相机宽高比、动画时刻和随机样本会影响画面。带有早期动画链接的示例还保留旧版操作记录。

[57 号](57_GodRay/README.md) 和 [59 号](59_MotionBlur/README.md) 的手机图分别拍摄于最后的光源遮挡和运动矢量修正之前。两个示例的 Windows 图均已更新。

[基础示例图集](../README.md#基础示例图集) · [Android 安装与验证](../document/BUILD_Android.md) · [截图目录](../preview) · [公共面板](common/ClassicPanel.h) · [背景绘制](common/ClassicBackdrop.h)

[Windows 构建与验证](../document/BUILD_Windows.md) · [CMake 目标](CMakeLists.txt) · [公共渲染流程](../Engine/Monkey/Demo/DemoBase.cpp) · [着色器目录](assets/shaders/)

## 按问题选例

- 研究一次绘制怎样提交，先看 [2 号三角形](2_Triangle/README.md)，再对照 3 至 8 号逐层封装。
- 比较数据传递方式，依次读 [12 号推送常量](12_PushConstants/README.md)、[13 号动态偏移](13_DynamicUniformBuffer/README.md) 和 [20 号材质](20_Material/README.md)。
- 比较同一目标的不同实现，可看 15 与 16、18 至 20、31 与 32、36 与 48、41 与 42，以及 44、61、62 号。
- 检查跨阶段同步，重点读 17 号输入附件、25 号泛光、43 号粒子、53 号环境光遮蔽和 69 号分块光照。

## 运行条件

以下命令从仓库根目录执行，假设已按构建指南配置 Windows x64 Release。常规路径使用 Vulkan 1.1，GPU 辅助校验模式申请 Vulkan 1.2 功能。每个示例为独立进程，必须保留模型、字体和纹理等资源文件。

```powershell
cmake --build build --config Release --parallel 12
python tools/compile_shaders.py
python tools/validate_examples.py --only (1..72) --rebuilt --gpu-assisted --capture --frames 12
python tools/validate_examples.py --only 1 6 8 9 10 12 13 14 17 19 20 22 24 26 27 28 29 30 31 32 33 34 35 36 37 38 39 41 42 43 45 48 52 53 55 56 60 64 65 66 67 68 69 70 71 72 --exercise --frames 36 --logs build/validation/options
```

- Windows 版 62 至 68 号需要 `VK_NV_ray_tracing`。63 至 68 号还使用描述符索引。71 号需要 NVIDIA SM 内建变量等扩展。Android 版使用 [KHR 光线查询](../Android/app/src/main/shaders/rayquery/query.comp) 和 [子组操作](../Android/app/src/main/shaders/71_ShuffleIntrinsics/shuffle.frag)。
- 36 号需要多视图，39 至 40 号使用查询，46 至 48 号使用几何着色器，49 至 50 号使用曲面细分。实际可用功能由设备决定。
- 目录中的 `compile.py` 重建本组二进制文件。若多个示例共用着色器，需使用文档链接指向的目录。1 号的着色器内嵌在 ImGui 渲染代码中。
- 校验脚本记录每个进程的退出状态、成功呈现次数、警告与错误，并可回读末帧。单色检查不能判断艺术效果，也不能覆盖面板的全部参数组合。
- 原有示例中 46 个支持 `--exercise`。脚本可切换 63 个控件，单例文档列出具体取值。测试按帧改变选项，未遍历所有参数组合。
- [骨骼动画纹理](common/SkinAnimation.h)、[级联阴影](common/ShadowCascades.h)、[光追场景加载](common/RayTracingScene.cpp) 和 [光追同步](common/RayTracingSync.h) 由多个示例共享。

## 窗口、三角形与基础资源

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [1_HelloIMGUI](1_HelloIMGUI/README.md) | ImGui 窗口与 Vulkan 呈现 | 拖动进度滑块，追踪刻度、指针与绘制列表怎样一起更新。 |
| [2_Triangle](2_Triangle/README.md) | 旋转的彩色三角形 | 直接使用 Vulkan 创建一个可持续旋转的索引三角形，认识交换链与渲染通道的关系。 |
| [3_DemoBase](3_DemoBase/README.md) | 提取公共渲染流程 | 用 DemoBase 重现 2 号的画面，找出示例代码和引擎之间的职责边界。 |
| [4_OptimizeBuffer](4_OptimizeBuffer/README.md) | 统一缓冲区管理 | 把三角形的内存分配、绑定和映射交给 DVKBuffer。 |
| [5_OptimizeCommandBuffer](5_OptimizeCommandBuffer/README.md) | 封装一次性传输命令 | 将几何上传与反复执行的绘制命令分开，观察 DVKCommandBuffer 负责的工作。 |
| [6_ImageGUI](6_ImageGUI/README.md) | 用界面控制三角形 | 让控件实际改变模型旋转和渲染通道的清屏颜色。 |
| [7_UniformBuffer](7_UniformBuffer/README.md) | 片元着色器的数值参数 | 用统一缓冲控制黑白渐变带，观察参数与像素结果的对应关系。 |
| [8_OptimizeVertexIndexBuffer](8_OptimizeVertexIndexBuffer/README.md) | 封装顶点与索引缓冲 | 将顶点布局、索引格式与上传操作收进专用缓冲类。 |

## 网格、管线与纹理

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [9_LoadMesh](9_LoadMesh/README.md) | 从 OBJ 载入网格 | 用 Suzanne 猴头替换手写三角形，观察网格、节点和法线各自的作用。 |
| [10_Pipelines](10_Pipelines/README.md) | 同一网格的三条图形管线 | 在三个视口中重复绘制相同几何，比较不同管线状态和着色结果。 |
| [11_Texture](11_Texture/README.md) | 皮肤纹理和预积分光照 | 在头部模型上组合基础颜色、法线和预积分查找表。 |
| [12_PushConstants](12_PushConstants/README.md) | 逐网格推送常量 | 用推送常量传递小屋每个子网格的模型矩阵。 |
| [13_DynamicUniformBuffer](13_DynamicUniformBuffer/README.md) | 动态统一缓冲偏移 | 在一块缓冲中保存多份子网格参数，用动态偏移选取当前记录。 |
| [14_TextureArray](14_TextureArray/README.md) | 纹理数组与地形混合 | 用同一套描述符访问多层地表颜色和法线，观察材质沿山体的分布。 |
| [15_Texture3D](15_Texture3D/README.md) | 三维颜色查找表 | 在四个区域中同时查看原图、调色结果和三维纹理的切片。 |
| [16_OptimizeShaderAndLayout](16_OptimizeShaderAndLayout/README.md) | 着色器反射与管线布局 | 沿用 15 号的四视图调色场景，比较自动生成布局后的资源绑定流程。 |

## 附件、材质与后处理

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [17_InputAttachments](17_InputAttachments/README.md) | 输入附件与子通道 | 在一次渲染通道内生成多个附件，再从当前像素读取它们。 |
| [18_DeferredShading](18_DeferredShading/README.md) | 延迟着色与位置附件 | 将小屋几何信息写入 G-buffer，再由全屏绘制计算多光源照明。 |
| [19_OptimizeDeferredShading](19_OptimizeDeferredShading/README.md) | 由深度重建位置 | 在延迟着色中省去独立位置附件，利用深度和相机参数恢复空间位置。 |
| [20_Material](20_Material/README.md) | 用材质管理延迟着色 | 在 19 号的渲染流程中使用 DVKMaterial 管理两条子通道管线。 |
| [21_Stencil](21_Stencil/README.md) | 模板缓冲与遮罩 | 利用模板值限定后续模型绘制的可见区域。 |
| [22_RenderTarget](22_RenderTarget/README.md) | 离屏渲染与滤镜库 | 先渲染带贴图的小屋，再把离屏颜色作为全屏滤镜的输入。 |
| [23_OptimizeRenderTarget](23_OptimizeRenderTarget/README.md) | 封装离屏目标与四色滤镜 | 将离屏附件和渲染通道封装为 DVKRenderTarget，保留一条便于追踪的 CGA 滤镜路径。 |
| [24_EdgeDetect](24_EdgeDetect/README.md) | 基于法线的边缘检测 | 在屏幕空间比较相邻像素的表面方向，提取小屋的轮廓和折角。 |
| [25_Bloom](25_Bloom/README.md) | 亮区提取和泛光 | 将高亮区域缩小并模糊，再与原始场景合成。 |

## 骨骼动画与实例

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [26_SkeletonMatrix4x4](26_SkeletonMatrix4x4/README.md) | 矩阵骨骼蒙皮 | 用逐骨骼的四阶矩阵变换角色顶点，建立后续压缩示例的参考画面。 |
| [27_SkeletonPackIndexWeight](27_SkeletonPackIndexWeight/README.md) | 打包骨骼索引和权重 | 降低顶点携带蒙皮信息的开销，观察打包前后同一动画的差异。 |
| [28_SkeletonQuat](28_SkeletonQuat/README.md) | 双四元数蒙皮 | 用实部与对偶部表示骨骼的刚体变换，比较两条顶点计算路径。 |
| [29_SkinInTexture](29_SkinInTexture/README.md) | 将骨骼动画烘焙为纹理 | 用纹理保存不同时间的骨骼姿态，让顶点着色器按帧读取。 |
| [30_SkinInstance](30_SkinInstance/README.md) | 实例化骨骼动画 | 在一次实例绘制中复用同一角色的网格和动画纹理。 |

## 抗锯齿与实例绘制

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [31_MSAA](31_MSAA/README.md) | 多重采样抗锯齿 | 观察多重采样如何改变密集线条的覆盖率。 |
| [32_FXAA](32_FXAA/README.md) | 屏幕空间快速近似抗锯齿 | 在离屏球体图像上执行 FXAA，从最终像素亮度估计边缘。 |
| [33_InstanceDraw](33_InstanceDraw/README.md) | 实例化绘制 | 用单份网格和多条实例属性绘制大量模型，减少重复绑定。 |

## 阴影、间接绘制与查询

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [34_SimpleShadow](34_SimpleShadow/README.md) | 基础阴影映射 | 从光源位置生成深度纹理，在主相机绘制时判断表面是否被遮挡。 |
| [35_PCFShadow](35_PCFShadow/README.md) | PCF 软阴影 | 通过多次深度比较的平均值减轻阴影边缘锯齿。 |
| [36_OmniShadow](36_OmniShadow/README.md) | 多视图全向阴影 | 把点光源的六个观察方向同时写到立方体深度图。 |
| [37_CascadedShadow](37_CascadedShadow/README.md) | 四级级联阴影 | 将不同覆盖范围的阴影投影放入一张四分区图集。 |
| [38_IndirectDraw](38_IndirectDraw/README.md) | 间接索引绘制 | 用命令缓冲中的一组间接参数绘制地表上的成片树木。 |
| [39_OcclusionQueries](39_OcclusionQueries/README.md) | 遮挡查询 | 让深度测试结果参与球体的可见性判断。 |
| [40_QueryStatistics](40_QueryStatistics/README.md) | 图形管线统计 | 在绘制时统计输入图元和不同着色阶段的工作量。 |

## 计算、几何和细分着色器

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [41_ComputeShader](41_ComputeShader/README.md) | 计算着色器图像处理 | 用独立的计算管线生成对比度、伽马和反色结果。 |
| [42_OptimizeComputeShader](42_OptimizeComputeShader/README.md) | 封装计算管线和描述符 | 用 DVKCompute 重写 41 号的三个图像处理操作。 |
| [43_ComputeParticles](43_ComputeParticles/README.md) | 计算粒子与顶点缓冲共享 | 让计算着色器更新粒子，图形管线直接读取同一块缓冲绘制点。 |
| [44_ComputeRaytracing](44_ComputeRaytracing/README.md) | 计算着色器光线追踪 | 使用普通计算管线从每个像素发射视线并写入结果图像。 |
| [45_ComputeFrustum](45_ComputeFrustum/README.md) | 计算着色器视锥剔除 | 用视锥平面筛选球体实例，并在第二个视角观察筛选结果。 |
| [46_GeometryHouse](46_GeometryHouse/README.md) | 几何着色器生成小屋 | 从少量点输入生成具有屋顶和墙面的彩色图元。 |
| [47_DebugNormal](47_DebugNormal/README.md) | 法线方向可视化 | 将猴头表面的法线绘制成短线，辅助检查网格和变换。 |
| [48_GeometryOmniShadow](48_GeometryOmniShadow/README.md) | 几何着色器全向阴影 | 通过几何阶段把三角形复制到点光源的六个方向。 |
| [49_SimpleTessellation](49_SimpleTessellation/README.md) | 三种细分域的线框 | 用独立视口比较三角形、四边形和等值线细分。 |
| [50_PNTessellation](50_PNTessellation/README.md) | PN 三角形曲面细分 | 利用原始三角形的顶点和法线生成更平滑的曲面。 |

## 场景交互与多阶段渲染

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [51_Pick](51_Pick/README.md) | 鼠标射线拾取 | 把屏幕指针转换成世界空间射线，找出它与场景三角形的交点。 |
| [52_HDRPipeline](52_HDRPipeline/README.md) | 高动态范围后处理 | 串联场景颜色、亮度估计、高亮提取和模糊，最终映射到可显示的颜色范围。 |
| [53_SSAO](53_SSAO/README.md) | 计算着色器屏幕空间环境光遮蔽 | 利用屏幕深度估计接触阴影，观察小屋墙角和屋檐下的遮蔽。 |
| [54_ThreadedRendering](54_ThreadedRendering/README.md) | 多线程录制次级命令缓冲 | 将粒子绘制任务分给工作线程，最后由主命令缓冲执行。 |
| [55_PBR_DirectLighting](55_PBR_DirectLighting/README.md) | 直接光照下的物理材质 | 用同一双鞋观察金属度、粗糙度和光照强度对高光的影响。 |
| [56_PBR_IBL](56_PBR_IBL/README.md) | 基于图像的环境光照 | 在 55 号的材质上加入环境漫反射与粗糙镜面反射。 |
| [57_GodRay](57_GodRay/README.md) | 径向散射光束 | 从发光轮廓与遮挡关系生成向外扩散的光束。 |
| [58_Imposter](58_Imposter/README.md) | 多视角替身纹理 | 用预先绘制的多视角图集近似三维模型，降低主场景的几何开销。 |
| [59_MotionBlur](59_MotionBlur/README.md) | 速度缓冲与运动模糊 | 通过相邻帧的变换估计屏幕速度，让风车叶片沿运动方向产生模糊。 |
| [60_DepthPeeling](60_DepthPeeling/README.md) | 深度剥离透明合成 | 分层捕获透明模型的前后表面，观察重叠几何的合成顺序。 |

## CPU 与硬件光线追踪

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [61_CPURayTracing](61_CPURayTracing/README.md) | CPU 光线追踪与纹理展示 | 在 CPU 上计算球体和地面的反射，再通过 Vulkan 上传和显示图像。 |
| [62_RTXRayTracingBasic](62_RTXRayTracingBasic/README.md) | 硬件光追的最小三角形 | 用一组三角形几何和三个光追着色阶段展示最小追踪流程。 |
| [63_RTXRayTracingMesh](63_RTXRayTracingMesh/README.md) | 光追加载 glTF 场景 | 在室内场景中为每条命中射线找到正确的三角形、顶点属性和材质。 |
| [64_RTXRayTracingSimple](64_RTXRayTracingSimple/README.md) | 随机采样和多次反弹 | 在室内模型上生成多条随机射线，观察样本数量与噪点的关系。 |
| [65_RTXRayTracingReflection](65_RTXRayTracingReflection/README.md) | 反射与材质散射 | 在多次反弹路径中加入材质相关的反射，观察不同表面的响应。 |
| [66_RTXRayTracingHitGroup](66_RTXRayTracingHitGroup/README.md) | 多个命中组与材质分派 | 用多组最近命中着色器处理不同类型的表面。 |
| [67_RTXRayTracingMonteCarlo](67_RTXRayTracingMonteCarlo/README.md) | 蒙特卡洛逐帧累积 | 对四个角色所在场景持续采样，让静止画面逐渐收敛。 |
| [68_RTXPathTracing](68_RTXPathTracing/README.md) | 路径追踪与多重重要性采样 | 在室内场景中结合直接光源采样和材质采样估计路径能量。 |

## 分块光照、字体与细节层级

| 示例 | 主题 | 观察重点 |
| --- | --- | --- |
| [69_TileBasedForwardRendering](69_TileBasedForwardRendering/README.md) | 分块前向光照 | 在屏幕分块内筛选可见灯光，让片元阶段只遍历本块的灯光列表。 |
| [70_SDFFont](70_SDFFont/README.md) | 有符号距离场字体 | 用距离纹理绘制可调边缘、描边、发光和阴影的字符。 |
| [71_ShuffleIntrinsics](71_ShuffleIntrinsics/README.md) | 子组与硬件执行单元可视化 | 按实际子组大小绘制色标，区分通道号、执行单元与首个活动调用。 |
| [72_MeshLOD](72_MeshLOD/README.md) | 网格简化与细节层级 | 为同一个猴头模型准备多组索引，比较三角形预算与轮廓保真度。 |
