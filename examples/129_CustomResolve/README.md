# 129 自定义多重采样解析

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Samples.frag](../assets/shaders/129_CustomResolve/Samples.frag) · [Combine.frag](../assets/shaders/129_CustomResolve/Combine.frag)

第一个片段着色器为每个像素的四个采样点写入不同颜色。区域屏障后进入自定义解析阶段，使用多重采样输入附件自己组合采样值。源管线声明的第二个颜色槽在绘制时留空。

![129_CustomResolve · Windows · NVIDIA GeForce RTX 4080 · `Mean`](../../preview/129_CustomResolve.png)

Windows · NVIDIA GeForce RTX 4080 · `Mean`

## 工作原理

多重采样图像中的一个像素有多个独立颜色。自定义解析允许片元着色器在同一像素位置逐个读取它们，再自行决定输出一个什么值。平均值会平滑差异，逐通道最大值突出强信号，最大值减最小值则把采样之间的分歧直接画出来。

**设备准备**　在 [85 号](../85_LocalRead/README.md)的 `dynamicRenderingLocalRead` 基础上，再看 `customResolve` 怎样让着色器决定四个样本的合并规则。基础功能 `sampleRateShading` 则用在生成样本的一侧。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L70) → [准备资源](Demo.cpp#L72-L114) → [录制命令](Demo.cpp#L116-L163)

## 实现步骤

### 1. 准备四采样输入

开启动态渲染局部读取、采样着色、自定义解析与未使用附件特性。多采样图像同时作为颜色附件和输入附件，把对应视图按局部读取布局写进描述符。 [Demo.cpp · L72–83](Demo.cpp#L72-L83)

### 2. 区分源与解析管线

源管线声明两个颜色槽并使用四采样。解析管线通过附加信息开启自定义解析，描述单采样目标，第二个解析格式标为未定义。实际绘制只接入第一个槽。 [Demo.cpp · L85–113](Demo.cpp#L85-L113)

### 3. 连接源和目标

将四采样图像装进颜色槽 0，将单采样画布放入该槽的解析目标。附件的解析模式与渲染实例标志都要选择自定义路径，然后绘制源图。 [Demo.cpp · L118–140](Demo.cpp#L118-L140)

### 4. 让四次采样可区分

由 `gl_SampleID` 改变环心、相位和颜色。即使在几何内部，各采样也会得到不同结果，便于直接观察三种解析算法的差别。 [Samples.frag · L16–21](../assets/shaders/129_CustomResolve/Samples.frag#L16-L21)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1);
float s = float(gl_SampleID);
float ink = sin(32. * length(p - vec2(.023 * s, 0)) + .75 * s - 3. * pc.time + 4. * p.y);
float blend = smoothstep(.15, .97, ink);
vec3 c = .6 + .4 * cos(s * 1.7 + vec3(.1, 2.3, 4.1) + uv.x * 4.);
color = vec4(mix(vec3(.02, .03, .085), c, blend), 1.);
```

### 5. 建立像素局部依赖

从颜色输出写入同步到片元输入附件读取，依赖带有按区域标志。在同一个渲染实例内开始自定义解析，绑定输入附件集合并画全屏三角形。 [Demo.cpp · L144–161](Demo.cpp#L144-L161)

### 6. 合成单个像素

遍历四个样本，同时维护和、逐通道最小值与最大值。最亮档允许不同通道来自不同样本。最后才乘亮度系数并附加沿横轴的微小渐变。 [Combine.frag · L18–27](../assets/shaders/129_CustomResolve/Combine.frag#L18-L27)

```glsl
vec3 total = vec3(0), lo = vec3(1), hi = vec3(0);
for (int i = 0; i < 4; i++)
{
    vec3 c = subpassLoad(samples, i).rgb;
    total += c;
    lo = min(lo, c);
    hi = max(hi, c);
}
vec3 v = pc.mode == 0 ? .25 * total : pc.mode == 1 ? hi : hi - lo;
color = vec4(v * (.75 + .5 * pc.value) + .04 * uv.x, 1);
```

## 动手验证

在左上角用 `Mode` 切换 `Mean`、`Brightest`、`Sample spread`。

比较均值、逐通道最大值和极差三种解析结果。图案刻意放大采样差异，普通固定功能平均会抹去部分亮纹。

本次 Windows 验证记录为 `4 samples to 1 / slot 1 unbound`。

**对照实验**　设某通道四次读数为 0、0.2、0.8、1，在最终调色前应得到 0.5、1、1。再全部换成 0.6，三档变为 0.6、0.6、0。此时差异图仍可能保留横向渐变。

**排查方法**　差异图几乎没有结构时，先确认着色器确实按采样编号产生不同颜色。若输入附件读数异常，核对输入附件索引、局部读取布局、区域屏障和进入解析阶段的命令次序。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 129_CustomResolve
.\build\examples\Release\129_CustomResolve.exe
python tools/validate_examples.py --only 129 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_custom_resolve / unused attachments`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 在同一颜色附件上读写](../128_AttachmentFeedback/README.md) · [下一例 · 非对齐顶点和自定义重启索引](../130_VertexCompatibility/README.md)
