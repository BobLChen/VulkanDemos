# 100 光线查询与实例级阴影

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Crystals.comp](../assets/shaders/100_RayQueries/Crystals.comp)

使用三角形底层加速结构与 19 个实例构建顶层加速结构。在计算着色器中跟踪主光线，再从地板发出终遇即止的阴影查询。

![100_RayQueries · Windows · NVIDIA GeForce RTX 4080 · `Facets`](../../preview/100_RayQueries.png)

Windows · NVIDIA GeForce RTX 4080 · `Facets`

<details>
<summary>查看 Android 真机截图</summary>

![100_RayQueries · Android · Adreno 740 · Facets](../../preview/100_RayQueries_Android.png)

Android · Adreno 740 · Facets

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 100 --exercise --frames 7 --logs build/validation/100-frame7
```

</details>

## 工作原理

在普通计算着色器内发起射线查询，可以沿用原来的计算管线与控制流。底层加速结构（BLAS）保存一颗晶体的几何，顶层结构（TLAS）保存 19 份变换及实例编号。主查询要找最近的交点，地面阴影则只需判断通向光源的路径是否被遮挡。

**设备准备**　沿用 [75 号](../75_BufferDeviceAddress/README.md)的 `bufferDeviceAddress`。先用 `accelerationStructure` 构建几何与实例的层次，再用 `rayQuery` 在计算着色器中发起查询。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L21) → [查询和启用特性](Demo.cpp#L24-L60) → [准备资源](Demo.cpp#L65-L77) → [录制命令](Demo.cpp#L198-L207)

## 实现步骤

### 1. 开启查询路径

在 [构造函数](Demo.cpp#L11-L21) 中登记延迟主机操作、加速结构和光线查询三个扩展。在 `EnableDeviceFeatures` 中把设备地址、加速结构和光线查询的支持结构串起来，逐项检查后再填写请求链。 [Demo.cpp · L24–60](Demo.cpp#L24-L60)

场景建好后，查看 [描述符写入](Demo.cpp#L179-L194)。计算阶段从绑定 1 读取顶层加速结构，查询结果写到绑定 0 的存储图。

### 2. 只建一次晶体几何

在本例的 `CreateScene` 中沿环形取 12 条边，每条边分别连接上下两个尖顶，得到 24 个不透明三角形。将顶点地址和步幅填入几何描述，构建底层结构后查询其设备地址。 [Demo.cpp · L138–163](Demo.cpp#L138-L163)

### 3. 理解构建过程

先用图元数量查询结构本体和临时空间的尺寸。为本体创建句柄，将临时地址按设备要求对齐，再用 `vkCmdBuildAccelerationStructuresKHR` 记录构建。后续读取之前要建立构建写入的可见性。 [Demo.cpp · L79–126](Demo.cpp#L79-L126)

### 4. 放置多个实例

每个实例引用同一份 BLAS 地址，但有自己的变换与 `instanceCustomIndex`。[BuildTopLevel](Demo.cpp#L128-L136) 将实例数组作为顶层构建输入，再通过加速结构的专用描述符写入方式把 TLAS 暴露给着色器。 [Demo.cpp · L164–195](Demo.cpp#L164-L195)

### 5. 先求主光线

由像素坐标和相机基向量得到方向。如果射线朝下，先解析求出地面距离作为搜索上界。查询循环推进到结束后读取已提交的三角形交点，从而排除地面背后的几何。 [Crystals.comp · L32–39](../assets/shaders/100_RayQueries/Crystals.comp#L32-L39)

```glsl
bool floorHit = dir.y < -.0001;
float farT = floorHit ? -eye.y / dir.y : 90.;
rayQueryEXT q;
rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 255, eye, .001, dir, farT);
while (rayQueryProceedEXT(q))
{
}
bool hit = rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT;
```

### 6. 解释命中的晶面

用实例自定义编号选择底色，用图元编号除以二得到所在的环边，最低位区分上下两面。这里利用已知双锥体的生成规则恢复近似法线，不需要单独读取法线缓冲。 [Crystals.comp · L41–56](../assets/shaders/100_RayQueries/Crystals.comp#L41-L56)

### 7. 再做遮挡测试

只有主射线未命中晶体并且到达地面时，才从地面向光源发出第二条射线。设置非零起始距离和首个命中即终止的标志，无遮挡时使用完整地板亮度。 [Crystals.comp · L61–75](../assets/shaders/100_RayQueries/Crystals.comp#L61-L75)

## 动手验证

在左上角用 `Mode` 切换 `Facets`、`Shadow mask`、`Instance ID`。

对比晶面、阴影掩码、实例编号。相机绕场景旋转，Amount 调节视点高度。

本次 Windows 验证记录为 `24 triangles / 19 instances`。

**对照实验**　先看 Instance ID，同一晶体的各面应共用底色。再看 Shadow mask，比较有遮挡和无遮挡的地板。调节 `Amount` 抬高相机，观察阴影和晶体的相对位置。结合 101 号比较两种着色组织方式。

**排查方法**　若晶体消失但地板仍显示，先检查顶层实例的引用地址、可见掩码和主查询上界。若颜色按三角形随机跳变，确认取的是实例自定义编号而不是图元编号。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 100_RayQueries
.\build\examples\Release\100_RayQueries.exe
python tools/validate_examples.py --only 100 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_ray_query / VK_KHR_acceleration_structure`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 浮点运算约束与分支提示](../99_FloatControls/README.md) · [下一例 · 光追管线、着色器绑定表与位置获取](../101_TracePipeline/README.md)
