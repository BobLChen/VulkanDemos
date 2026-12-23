# 128 在同一颜色附件上读写

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pattern.frag](../assets/shaders/128_AttachmentFeedback/Pattern.frag) · [Fold.frag](../assets/shaders/128_AttachmentFeedback/Fold.frag)

第一遍生成图案，第二遍将同一子资源同时绑定为纹理和颜色附件。屏障使第一遍写入对后续采样可见，第二遍把写入区域限制在右侧，并将整数取样坐标限制在左侧。动态命令只对颜色启用反馈。

![128_AttachmentFeedback · Windows · NVIDIA GeForce RTX 4080 · `Mirror`](../../preview/128_AttachmentFeedback.png)

Windows · NVIDIA GeForce RTX 4080 · `Mirror`

## 工作原理

同一张图像可以在一次绘制中既作为纹理又作为颜色附件。要使结果确定，先让前一次绘制的写入可见，再保证当前绘制读取的纹素不被同时改写。这里把画面沿中线划开，左半张作为只读来源，右半张作为输出，用这个空间约束避开相互覆盖。

**设备准备**　`attachmentFeedbackLoopLayout` 对应附件的读写布局，`attachmentFeedbackLoopDynamicState` 对应命令中启用反馈的时机。对照两次绘制分别检查布局和依赖。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L58) → [准备资源](Demo.cpp#L62-L93) → [录制命令](Demo.cpp#L95-L146)

## 实现步骤

### 1. 声明资源和动态状态

创建同时支持颜色附件、采样、反馈和复制的图像。描述符与渲染附件使用同一个反馈布局。第一条管线生成图案，第二条管线将反馈启用状态列为动态状态。 [Demo.cpp · L60–91](Demo.cpp#L60-L91)

### 2. 画出完整底图

将图像从未定义布局转入反馈布局，使用清除并存储的附件操作，在整个范围绘制。图案中心放在横向四分之一处，正好是后续读取区域的中心。 [Demo.cpp · L97–116](Demo.cpp#L97-L116)

### 3. 建立两遍之间的依赖

把第一次颜色写入开放给片元采样和第二次颜色附件读写。保持图像布局不变，将第二遍的加载操作改为保留已有内容。 [Demo.cpp · L119–123](Demo.cpp#L119-L123)

```cpp
Barrier(cmd, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
target.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
```

### 4. 约束写入范围

以整数除法计算中线，第二遍渲染区域和裁剪矩形都从中线开始。保留全屏视口以维持原坐标系，再用动态命令仅对颜色方面启用反馈。 [Demo.cpp · L124–136](Demo.cpp#L124-L136)

### 5. 生成反射坐标

将右半屏沿水平方向翻转并展开到一个完整单位区间。万花筒档折叠极角，扫描线档对横坐标施加正弦位移。这些变换可能把坐标推到单位区间外。 [Fold.frag · L19–28](../assets/shaders/128_AttachmentFeedback/Fold.frag#L19-L28)

### 6. 把读取锁在左半屏

先取周期小数，再按半幅宽度转换成整数纹素，最后钳制到最大合法下标。`texelFetch` 只取指定位置，避免在线性过滤时跨过中线。 [Fold.frag · L30–36](../assets/shaders/128_AttachmentFeedback/Fold.frag#L30-L36)

```glsl
ivec2 size = ivec2(dims.x / 2, dims.y);
ivec2 loc = clamp(ivec2(fract(q) * vec2(size)), ivec2(0), size - 1);
vec3 c = texelFetch(page, loc, 0).rgb;
if (pc.mode == 2)
{
    c *= .7 + .3 * sin(gl_FragCoord.y * 1.57);
}
```

### 7. 送到公共画布

第二遍结束后才把图像转为复制源。一次复制整张图，保留左边的原始参照以及右边的反馈结果，供公共界面合成和回读。 [Demo.cpp · L138–144](Demo.cpp#L138-L144)

## 动手验证

在左上角用 `Mode` 切换 `Mirror`、`Kaleidoscope`、`Scan lines`。

左半屏保留源图，右侧分别显示镜像、万花筒与带扫描线的扭曲。反馈布局本身不会消除同一像素的并发读写冲突。

本次 Windows 验证记录为 `Source left / feedback right`。

**对照实验**　画布宽 1281 时中线为 640，最大读取列是 639，写入范围是 640 至 1280。对镜像和扰动两种坐标都做一次这个边界检查，确认奇数宽度下也不会交叉。

**排查方法**　中线附近闪烁时先检查纹素钳制上限和裁剪起点是否一致。若左侧整体变色，检查第二遍的加载操作、渲染范围及是否在第一遍结束后正确存储。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 128_AttachmentFeedback
.\build\examples\Release\128_AttachmentFeedback.exe
python tools/validate_examples.py --only 128 --exercise --frames 7 --capture
```

主要接口为 `Attachment feedback loop / dynamic aspect`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 低延迟标记与呈现节奏](../127_LatencyMarkers/README.md) · [下一例 · 自定义多重采样解析](../129_CustomResolve/README.md)
