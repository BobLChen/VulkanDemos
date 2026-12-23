# 141 光追库的稳定着色器组句柄

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Finish.rchit](../assets/shaders/141_RayLibrary/Finish.rchit)

把射线生成、未命中和最近命中三个着色器组预编译为光追管线库。先查询库的组句柄，再链接到可执行管线，逐字节比较链接前后的句柄，最后构建并使用着色器绑定表。

![141_RayLibrary · Windows · NVIDIA GeForce RTX 4080 · `Jade`](../../preview/141_RayLibrary.png)

Windows · NVIDIA GeForce RTX 4080 · `Jade`

## 工作原理

光追管线库把可以复用的着色器组先编译出来，最终链接时再组成可执行管线。着色器绑定表依靠组句柄标识入口。若要提前准备这些记录，就需要确认库中的句柄在链接后仍然有效。本例在同一次运行中对三个组逐字节做这个检查。

**设备准备**　先看 `VK_KHR_pipeline_library` 如何把光追管线分段。启用 `pipelineLibraryGroupHandles` 后，比较链接前后的着色器组句柄，确认绑定表采用的组顺序。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L22) → [查询和启用特性](Demo.cpp#L25-L79) → [准备资源](Demo.cpp#L118-L122) → [录制命令](Demo.cpp#L183-L192)

## 实现步骤

### 1. 先固定组顺序

本例的 `CreateRayPipeline` 先创建场景，按射线生成、未命中、最近命中的顺序准备三个阶段。前两个是通用组，最后一个是三角形命中组。把这份创建信息传给本例的 `CreatePipeline`。 [Demo.cpp · L126–156](Demo.cpp#L126-L156)

### 2. 声明库接口

把载荷上限定为 16 字节，对应四个浮点数，把命中属性上限定为 8 字节，对应两个重心坐标。加上管线库创建标志，创建并托管库对象。 [Demo.cpp · L83–92](Demo.cpp#L83-L92)

### 3. 查询链接前的原始数据

从光追属性中取得每个句柄的实际大小。分配两份等长数组，一次读取组 0 到 2 的原始字节。此处数据连续，尚未插入绑定表所需的对齐填充。 [Demo.cpp · L93–97](Demo.cpp#L93-L97)

### 4. 只链接已有库

将该库作为唯一输入，清除库标志和本地阶段、组列表。再次调用 `vkCreateRayTracingPipelinesKHR`。这次管线的组全部来自库，因此不再指定本地着色器和组。 [Demo.cpp · L100–108](Demo.cpp#L100-L108)

```cpp
link.libraryCount = 1;
link.pLibraries = &library;
info.pLibraryInfo = &link;
info.flags = 0;
info.stageCount = info.groupCount = 0;
info.pStages = nullptr;
info.pGroups = nullptr;
MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device, VK_NULL_HANDLE, m_PipelineCache, 1,
    &info, nullptr, &m_Pipeline));
```

### 5. 逐字节比较

以相同的起始组和数量读出最终句柄，比较两份完整数组。若任何一处不同立即报告错误，只有全部一致才写入三组稳定的状态信息。 [Demo.cpp · L110–115](Demo.cpp#L110-L115)

```cpp
MODERN_CHECK(query(m_Device, m_Pipeline, 0, 3, after.size(), after.data()));
if (before != after)
{
    throw std::runtime_error("Ray library shader handles changed on link");
}
m_Stats = "3 of 3 shader handles stable";
```

### 6. 按设备要求排布记录

本例的 `CreateShaderBindingTable` 从最终管线提取句柄，计算对齐后的起点与步幅。写入时源数组按句柄大小前进，目标数组按步幅前进。把三段地址分别交给射线生成、未命中和命中区。 [Demo.cpp · L158–181](Demo.cpp#L158-L181)

### 7. 切换材质验证管线

通过推送常量切换玉色、金色和边缘光。边缘光取三个重心分量中的最小值，越靠近任一三角形边，指数项越强。切换时不会重新链接库。 [Finish.rchit · L25–33](../assets/shaders/141_RayLibrary/Finish.rchit#L25-L33)

## 动手验证

在左上角用 `Mode` 切换 `Jade`、`Gold`、`Edge light`。

面板显示通过比对的组数。三个模式分别切换玉石、金属和轮廓着色。

本次 Windows 验证记录为 `3 of 3 shader handles stable`。

**对照实验**　假设句柄为 32 字节，基址对齐为 64 字节。比较数组占 96 字节，三条绑定表记录却分别从相对偏移 0、64、128 开始。对照拷贝循环分别标出源偏移和目标偏移。

**排查方法**　若比较通过但追踪结果异常，先检查绑定表步幅和组顺序。这里验证的是同一次库链接前后的稳定性，不能据此把原始组句柄作为跨设备或跨运行的持久化数据。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 141_RayLibrary
.\build\examples\Release\141_RayLibrary.exe
python tools/validate_examples.py --only 141 --exercise --frames 7 --capture
```

主要接口为 `EXT_pipeline_library_group_handles`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 快门采样与带时间的射线](../140_MotionBlur/README.md) · [下一例 · 二态透明度微映射](../142_OpacityMap/README.md)
