# 106 深度裁剪空间和独立钳制

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Ribbons.vert](../assets/shaders/106_ClipVolumes/Ribbons.vert) · [Ribbons.frag](../assets/shaders/106_ClipVolumes/Ribbons.frag)

以相同的裁剪坐标绘制有深度斜率的色带。通过视口扩展选择深度下界，并用独立的深度裁剪开关保留超出区间的几何。

![106_ClipVolumes · Windows · 深度裁剪空间和独立钳制](../../preview/106_ClipVolumes.png)

Windows · NVIDIA GeForce RTX 4080 · `Vulkan [0,1]`

<details>
<summary>查看 Android 真机截图</summary>

![106_ClipVolumes · Android · 深度裁剪空间和独立钳制](../../preview/106_ClipVolumes_Android.png)

Android · Adreno 740 · Vulkan [0,1]

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 106 --exercise --frames 7 --logs build/validation/106-frame7
```

</details>

## 工作原理

观察深度裁剪时要区分三个量。顶点写出的齐次坐标 z、裁剪规则允许的范围、光栅化后用于深度处理的数值。本例固定 w 为 1，给横向色带附加连续变化的 z，用另一条插值属性把原始 z 传给片元阶段。颜色由这条属性决定，因此能够看见哪些区间被保留。

**设备准备**　区分三个开关。`depthClipControl` 控制深度坐标约定，`depthClipEnable` 控制深度裁剪，基础特性 `depthClamp` 允许钳制超出范围的深度。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L62) → [准备资源](Demo.cpp#L64-L87) → [录制命令](Demo.cpp#L89-L114)

## 实现步骤

### 1. 检查三种状态的来源

基础深度钳制能力决定能否限制越界深度。深度裁剪控制扩展改变裁剪空间的约定，独立裁剪开关则允许直接选择是否做深度方向的几何裁剪。 [Demo.cpp · L21–62](Demo.cpp#L21-L62)

### 2. 建立三套状态

视口状态扩展控制 `negativeOneToOne`，光栅化扩展控制 `depthClipEnable`。第一档采用 0 到 1，第二档采用 −1 到 1。第三档打开钳制并明确关闭深度裁剪。 [Demo.cpp · L64–87](Demo.cpp#L64-L87)

### 3. 构造可预测的越界

用六个顶点画出一段矩形。z 的主项为 x 乘 1.43，叠加随条带编号变化的正弦项和滑块偏移。因为 w 固定，向左右延伸时会分别跨过近端与远端裁剪面。 [Ribbons.vert · L16–22](../assets/shaders/106_ClipVolumes/Ribbons.vert#L16-L22)

```glsl
const vec2 corners[6] = vec2[](vec2(0), vec2(1, 0), vec2(1), vec2(0), vec2(1), vec2(0, 1));
vec2 p = corners[gl_VertexIndex];
stripe = float(gl_InstanceIndex) / 28.;
float x = p.x * 1.9 - .95;
float y = (stripe + p.y * .026) * 1.7 - .83;
z = x * 1.43 + .27 * sin(stripe * 13. + pc.time) + pc.value - .34;
gl_Position = vec4(x, y, z, 1.);
```

### 4. 保持几何输入相同

每次只换管线，绘制顶点数保持 6，实例数保持 28。这样比较的是三种状态如何处理同一批裁剪坐标，避免相机或模型变化干扰判断。 [Demo.cpp · L89–114](Demo.cpp#L89-L114)

### 5. 读颜色判断原始区间

负值用暖色，0 到 1 用青色，大于 1 用紫色。片元颜色读取的是顶点传出的原始 z 插值。Clamp 下出现紫色说明几何保留下来，并不表示最后写进深度缓冲的值大于 1。 [Ribbons.frag · L7–10](../assets/shaders/106_ClipVolumes/Ribbons.frag#L7-L10)

## 动手验证

在左上角用 `Mode` 切换 `Vulkan [0,1]`、`Signed [-1,1]`、`Clamp`。

红色为负深度，青色位于零到一之间，紫色大于一。逐步切换并调节 Amount，检查两端的保留范围。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Vulkan [0,1]` | Clip before rasterization |
| `Signed [-1,1]` | Clip before rasterization |
| `Clamp` | Clamp, clipping disabled |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　冻结波动并固定滑块。先换到有符号范围，应该能看到原先被裁掉的一部分负值色带。再切到 Clamp，检查两侧越界部分是否都出现。拖动 `Amount` 追踪颜色分界线。

**排查方法**　若三档始终一致，先确认顶点输出确实跨过深度边界，再核对两个扩展结构分别挂在视口和光栅化状态上。若用 `gl_FragCoord.z` 替换原始属性，颜色判断的含义也会改变。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 106_ClipVolumes
.\build\examples\Release\106_ClipVolumes.exe
python tools/validate_examples.py --only 106 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_depth_clip_control / depth clip enable`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · Vulkan 版本差异与实时能力地图](../105_FeatureAtlas/README.md) · [下一例 · 最小纹理层级与边框分量映射](../107_MinimumLod/README.md)
