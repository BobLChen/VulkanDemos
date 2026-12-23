# 107 最小纹理层级与边框分量映射

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Mips.frag](../assets/shaders/107_MinimumLod/Mips.frag)

同一纹理创建三种最低层级视图。采样器请求第零层，硬件仍受视图最小值约束。桌面版另通过边框颜色分量映射指定边缘。

![107_MinimumLod · Windows · NVIDIA GeForce RTX 4080 · `All levels`](../../preview/107_MinimumLod.png)

Windows · NVIDIA GeForce RTX 4080 · `All levels`

<details>
<summary>查看 Android 真机截图</summary>

![107_MinimumLod · Android · Adreno 740 · All levels](../../preview/107_MinimumLod_Android.png)

Android · Adreno 740 · All levels

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 107 --exercise --frames 7 --logs build/validation/107-frame7
```

</details>

## 工作原理

层级编号越大，纹理的分辨率越低。一个图像视图可以限制允许访问的最精细层，即使着色器明确请求第 0 级，也要遵守该视图给出的最低 LOD。本例在一条 mip 链上创建三个视图，模拟同一纹理在不同精细程度下的可用范围。

**设备准备**　两个平台都检查 `minLod`，它决定视图能否限制可访问的层级。桌面版还会请求 `borderColorSwizzle`，读代码时把视图限制与边界颜色分开看。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L22) → [查询和启用特性](Demo.cpp#L25-L88) → [准备资源](Demo.cpp#L90-L149) → [录制命令](Demo.cpp#L151-L176)

## 实现步骤

### 1. 建立多尺度测试图

生成 256×256 的双色棋盘，用横向每 64 像素、纵向每 128 像素的分区改变方格大小。上传后多个 mip 层来源相同。这样一幅图里既能看见细格子消失，也能看见粗格子仍被保留。 [Demo.cpp · L92–109](Demo.cpp#L92-L109)

### 2. 固定采样条件

采样器开启层间线性过滤，最大层级覆盖整条 mip 链。边界外采用边框色。桌面路径另外配置边框的分量映射，红分量指定为零，因此不要把跨平台边框差异归结为 LOD。 [Demo.cpp · L115–130](Demo.cpp#L115-L130)

### 3. 同一图像派生三个视图

以 `i × 2.5` 得到最低层级 0、2.5、5。每个视图覆盖原图的 mip 链，用自己的描述符集合引用该视图与同一个采样器。这里没有复制三份像素。 [Demo.cpp · L131–138](Demo.cpp#L131-L138)

```cpp
for (int i = 0; i < 3; ++i)
{
    VkImageViewMinLodCreateInfoEXT minimum{VK_STRUCTURE_TYPE_IMAGE_VIEW_MIN_LOD_CREATE_INFO_EXT};
    minimum.minLod = float(i) * 2.5f;
    auto view = View(tex->image, tex->format, VK_IMAGE_VIEW_TYPE_2D, &minimum, uint32(tex->mipLevels));
    m_Views[i] = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
    WriteView(m_Views[i], 0, view, sampler);
}
```

### 4. 只切换资源视图

保持顶点、管线与布局不变，模式索引只选择 `m_Views[m_Mode]`。这样不会同时改变采样器过滤方式和视图约束，便于判断原因。 [Demo.cpp · L151–176](Demo.cpp#L151-L176)

### 5. 发出相同的 LOD 请求

三档都调用 `textureLod` 请求 0。最低值为 2.5 时，层间线性过滤会在相邻层之间混合。最低值为 5 时，一张 256 宽的图在该层只剩 8 个纹素宽。 [Mips.frag · L17–20](../assets/shaders/107_MinimumLod/Mips.frag#L17-L20)

```glsl
vec2 p = uv - .5;
float a = .13 * sin(pc.time);
vec2 q = .5 + mat2(cos(a), sin(a), -sin(a), cos(a)) * p * (.6 + .86 * pc.value);
color = textureLod(pattern, q, 0.);
```

## 动手验证

在左上角用 `Mode` 切换 `All levels`、`LOD 2.5`、`LOD 5`。

逐级限制高分辨率纹理，细格先消失，粗格随后变成平均色。增加 Amount 显示采样边框。

本次 Windows 验证记录为 `One mip chain / 3 image views`。

**对照实验**　关闭动画，依次观察 0、2.5 和 5，找到第一个混成均匀颜色的棋盘区域。再调大 `Amount` 使坐标超出边界，独立观察边框。比较时保持同一采样坐标范围。

**排查方法**　若所有视图都只有模糊结果，检查上传是否确实生成整条 mip 链、视图是否覆盖全部层级，以及采样器最大 LOD 是否被留为零。不要将最低 LOD 与视图起始层号混用。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 107_MinimumLod
.\build\examples\Release\107_MinimumLod.exe
python tools/validate_examples.py --only 107 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_image_view_min_lod`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 深度裁剪空间和独立钳制](../106_ClipVolumes/README.md) · [下一例 · 子组内统一控制流与活跃线程](../108_SubgroupFlow/README.md)
