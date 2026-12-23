# 85 动态渲染内的局部读取

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Geometry.frag](../assets/shaders/85_LocalRead/Geometry.frag) · [Light.frag](../assets/shaders/85_LocalRead/Light.frag)

在同一个动态渲染区间内，第一次绘制写入法线附件，第二次以 subpassLoad 读取同一像素。按区域同步，两次都从位置 0 写出，由动态映射决定写到哪个附件。法线附件无需在结束时写回。

![85_LocalRead · Windows · NVIDIA GeForce RTX 4080 · `Lighting`](../../preview/85_LocalRead.png)

Windows · NVIDIA GeForce RTX 4080 · `Lighting`

## 工作原理

把照明拆成先写法线、再读法线两个绘制。第二次绘制只用当前像素的第一阶段结果，因此可将中间图作为输入附件局部读取。整个过程保持在同一个动态渲染区间，临时法线图在该区间结束后就可以丢弃。

**设备准备**　在 [73 号](../73_DynamicRendering/README.md)的 `dynamicRendering` 基础上，Vulkan 1.4 的 `dynamicRenderingLocalRead` 允许在同一渲染区间内读取附件。找出生产数据的绘制与消费数据的绘制之间的屏障。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L43) → [准备资源](Demo.cpp#L45-L82) → [录制命令](Demo.cpp#L84-L139)

## 实现步骤

### 1. 准备两张附件

申请 Vulkan 1.4 的 `dynamicRenderingLocalRead`。`m_Gbuffer` 同时能当颜色附件和输入附件。把它的视图写入第二次绘制的描述符，布局须与渲染时的局部读取布局一致。 [Demo.cpp · L45–54](Demo.cpp#L45-L54)

### 2. 区分输出位置与附件下标

两条管线的片元着色器都向位置 0 输出。第一份映射让附件 0 接收该输出，附件 1 暂时不用。第二份映射反过来，让附件 1 接收输出。创建管线和记录命令时要选用相互匹配的映射。 [Demo.cpp · L55–81](Demo.cpp#L55-L81)

### 3. 开始唯一的渲染区间

法线图转到 `RENDERING_LOCAL_READ`，画布转到颜色附件布局。两张图都不需要载入旧内容，只有最终画布需要 STORE。法线图的 STORE_OP_NONE 在区间结束时生效，因此不妨碍区间内读取。 [Demo.cpp · L86–103](Demo.cpp#L86-L103)

### 4. 写入编码法线

用重复格子中的二维坐标构造半球法线，第三分量从球面方程恢复。把有符号法线缩放到 0 到 1 后写入 RGB，透明度标记有效区域。 [Geometry.frag · L16–20](../assets/shaders/85_LocalRead/Geometry.frag#L16-L20)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
p.x += .07 * sin(pc.time);
vec2 q = fract(p * 4.) * 2. - 1.;
float z = sqrt(max(0., 1. - dot(q, q)));
color = vec4(vec3(q, z) * .5 + .5, step(.1, z));
```

### 5. 同步同一像素的访问

首次绘制后，源范围是颜色输出写入，目标范围是片元着色器输入附件读取。`BY_REGION` 允许按区域建立依赖。映射只改变数据流向，不会自动建立这条内存依赖。 [Demo.cpp · L117–126](Demo.cpp#L117-L126)

```cpp
VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
memory.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
memory.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
memory.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
memory.dstAccessMask = VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
dependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
dependency.memoryBarrierCount = 1;
dependency.pMemoryBarriers = &memory;
vkCmdPipelineBarrier2(cmd, &dependency);
```

### 6. 读取并解码

第二次绘制换到画布输出。`subpassLoad` 从输入附件读取当前像素，乘二减一恢复法线，用它计算漫反射和高光。其他两档分别直接展示编码值和法线高度分带。 [Light.frag · L13–31](../assets/shaders/85_LocalRead/Light.frag#L13-L31)

## 动手验证

在左上角用 `Mode` 切换 `Lighting`、`Normals`、`Contour`。

切换法线、光照和轮廓，观察第二次绘制如何使用第一次的结果。

本次 Windows 验证记录为 `2 draws / 1 rendering scope`。

**对照实验**　先看 Normals，检查圆盘朝向与边缘遮罩。再切到 Lighting，确认高光随方向移动。最后选择 Contour，改变 `Amount` 查看法线 z 分量分带数量。三档都应保持两次绘制和一个渲染区间。

**排查方法**　若法线图正确但最终颜色为空，依次检查输入附件索引 0、绑定 0、两个输出位置映射及按区域屏障。需要任意邻域采样的模糊算法不能直接照搬这里的局部读取。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 85_LocalRead
.\build\examples\Release\85_LocalRead.exe
python tools/validate_examples.py --only 85 --exercise --frames 7 --capture
```

主要接口为 `Vulkan 1.4 / dynamicRenderingLocalRead`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 图形管线库分段编译与链接](../84_PipelineLibraries/README.md) · [下一例 · 主机与最优平铺图像直接拷贝](../86_HostImageCopy/README.md)
