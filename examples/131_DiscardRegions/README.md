# 131 丢弃矩形与反向裁剪

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/131_DiscardRegions/Scene.frag)

在同一条图形管线上动态设置两个丢弃矩形。包含模式只保留并集内的片段，排除模式留下并集之外的部分。第三种模式改用每个视口独立的反向裁剪矩形。

![131_DiscardRegions · Windows · NVIDIA GeForce RTX 4080 · `Keep windows`](../../preview/131_DiscardRegions.png)

Windows · NVIDIA GeForce RTX 4080 · `Keep windows`

## 工作原理

把两个矩形覆盖的像素合并为集合 W。包含模式绘制 W，排除模式绘制它在正常裁剪区域中的补集。第三档关闭这套测试，改用单个视口的反向裁剪。三档共享全屏三角形和着色器，所以空白区域的轮廓能直接反映固定功能测试的结果。

**设备准备**　从扩展列表区分丢弃矩形和排除式裁剪。后者还要启用 `exclusiveScissor`。先给定一个测试点，预测它落在矩形内外时分别会不会被保留。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L48) → [准备资源](Demo.cpp#L50-L75) → [录制命令](Demo.cpp#L77-L114)

## 实现步骤

### 1. 声明动态矩形能力

在管线创建链中预留两个丢弃矩形，在视口状态链中预留一个反向裁剪矩形。将几何范围、测试开关与丢弃模式列入动态状态，让切换时可以复用管线。 [Demo.cpp · L50–75](Demo.cpp#L50-L75)

### 2. 将比例换成像素

宽度由滑块控制，高度取屏幕的 56%，顶边在高度的 22% 处。把三个矩形中心分别放在宽度的四分之一、四分之三与二分之一处，左上角要减去半宽。 [Demo.cpp · L95–99](Demo.cpp#L95-L99)

```cpp
const int w = m_Extent.width, h = m_Extent.height;
const uint32 width = uint32(w * (.14f + .19f * m_Value)), height = uint32(.56f * h);
VkRect2D holes[] = {{{w / 4 - int(width / 2), int(.22f * h)}, {width, height}},
    {{3 * w / 4 - int(width / 2), int(.22f * h)}, {width, height}}};
VkRect2D center = {{w / 2 - int(width / 2), int(.22f * h)}, {width, height}};
```

### 3. 选择保留并集还是补集

前两档启用丢弃矩形，把两个侧窗写入连续的两个槽。第一档选择包含，第二档选择排除。第三档即使仍写入矩形数据，关闭开关后它们也不参与裁剪。 [Demo.cpp · L100–103](Demo.cpp#L100-L103)

### 4. 单独启用中心孔

只在第三档对视口 0 开启反向裁剪，写入中心矩形后绘制。每帧明确设置两种测试的开关，可以防止切换模式时把两组条件意外叠加。 [Demo.cpp · L104–110](Demo.cpp#L104-L110)

```cpp
VkBool32 enable = m_Mode == 2;
MODERN_DEVICE(vkCmdSetExclusiveScissorEnableNV)(cmd, 0, 1, &enable);
MODERN_DEVICE(vkCmdSetExclusiveScissorNV)(cmd, 0, 1, &center);

vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
const Push params = Params();
vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
```

### 5. 使用连续图案验证

片元颜色只由屏幕坐标和时间生成。暂停动画比较两种互补模式，沿窗口边界延长斜向波纹，能判断图案是否仍处于同一屏幕位置。 [Scene.frag · L14–20](../assets/shaders/131_DiscardRegions/Scene.frag#L14-L20)

## 动手验证

在左上角用 `Mode` 切换 `Keep windows`、`Cut windows`、`Cut center`。

拖动 Amount 调整两个窗口的宽度。前两种模式的着色区域互补，最后一种只裁掉中央一块。

**对照实验**　设宽度为 1000，Amount 为 0，两窗各宽 140，横向范围分别为 [180,320) 与 [680,820)。沿中线检查 x = 250 和 500 在三个模式下的可见性，第三档应仅挖去中心窗口。

**排查方法**　若第三档同时留下两侧孔，先检查丢弃矩形是否已关闭。若中心孔没有出现，确认反向裁剪启用数组的首元素与当前视口编号对应。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 131_DiscardRegions
.\build\examples\Release\131_DiscardRegions.exe
python tools/validate_examples.py --only 131 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_discard_rectangles / NV_scissor_exclusive`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 非对齐顶点和自定义重启索引](../130_VertexCompatibility/README.md) · [下一例 · 立方体贴图接缝](../132_CubeSeams/README.md)
