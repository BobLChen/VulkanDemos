# 117 四线程组投票与强制控制流汇合

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/117_QuadControl/Scene.frag)

启用完整四线程组及其导数规则，声明分支后最大程度重新汇合。按四个相邻片元分别计算任一命中和全部命中的投票。

![117_QuadControl · Windows · NVIDIA GeForce RTX 4080 · `Coverage`](../../preview/117_QuadControl.png)

Windows · NVIDIA GeForce RTX 4080 · `Coverage`

## 工作原理

四个相邻片元先分别判断自己是否落入金色条纹，再交换布尔结果。只要有一个命中，整组就可以点亮。若同时存在命中和未命中，这个四线程组便跨过了一条边。由此可用两次投票提取边界，无需先把遮罩写入纹理。

**设备准备**　先看 `shaderMaximalReconvergence` 如何约束分支汇合，再看 `shaderQuadControl` 对应的四通道操作。分清整个子组与单个四元组的范围。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L18) → [查询和启用特性](Demo.cpp#L21-L57) → [准备资源](Demo.cpp#L59-L70) → [录制命令](Demo.cpp#L72-L96)

## 实现步骤

### 1. 申请两项能力

先把最大重汇合与四线程控制的特性结构接到设备请求中。前者约束控制流分叉后的汇合，后者允许片元着色器明确指定四线程组的执行规则。 [Demo.cpp · L21–57](Demo.cpp#L21-L57)

### 2. 提交全屏绘制

复用 73 号示例的全屏顶点着色器，用当前片元着色器创建图形管线。在一次渲染内完成遮罩生成和投票，画布只接收最终颜色。 [Demo.cpp · L72–96](Demo.cpp#L72-L96)

### 3. 明确投票范围

阅读 `full_quads`、`quad_derivatives` 以及入口的 `maximally_reconverges` 声明。这里使用四线程投票，不能把参与者扩大成整个子组，否则边缘会随子组覆盖范围扩张。 [Scene.frag · L6–20](../assets/shaders/117_QuadControl/Scene.frag#L6-L20)

### 4. 生成逐片元遮罩

用半径构造等距环，用七倍极角的正弦项弯曲环线。取周期内前 43% 为命中区。先按各自的结果着色，让第一档留下投票前的参照。 [Scene.frag · L21–29](../assets/shaders/117_QuadControl/Scene.frag#L21-L29)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
float a = atan(p.y, p.x);
float ring = length(p) * (.5 + pc.value) * 73. + sin(7. * a + pc.time) * 1.7;
bool mark = fract(ring) < .43;
vec3 ink = vec3(.08, .34, .62);
if (mark)
{
    ink = vec3(.91, .62, .15);
}
```

### 5. 提取部分覆盖

同时算出至少一票与全票。第二档将至少一票映射为绿色，第三档要求至少一票且未得全票，所以内部填满和外部全空的组都会变暗。 [Scene.frag · L30–40](../assets/shaders/117_QuadControl/Scene.frag#L30-L40)

```glsl
bool anyMark = subgroupQuadAny(mark);
bool full = subgroupQuadAll(mark);
if (pc.mode == 1)
{
    ink = anyMark ? vec3(.18, .86, .71) : vec3(.04, .11, .21);
}
if (pc.mode == 2)
{
    ink = anyMark && !full ? vec3(1., .68, .18) : vec3(.02, .045, .09);
}
color = vec4(ink, 1.);
```

## 动手验证

在左上角用 `Mode` 切换 `Coverage`、`Any`、`Mixed only`。

Any 扩张被覆盖的像素，Mixed only 只标出组内覆盖结果不一致的边界。

**对照实验**　给一个组分别输入 0000、0100、1111。第二档应为暗、亮、亮，第三档为暗、亮、暗。暂停动画放大截图，找一段宽条纹，检查其内部在第三档是否消失。

**排查方法**　如果边界只剩命中的一侧，检查是否把投票放进了 `if (mark)`。所有成员都应在分支之后参与投票。图中检测的是程序生成条纹的边界，与三角形几何轮廓无关。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 117_QuadControl
.\build\examples\Release\117_QuadControl.exe
python tools/validate_examples.py --only 117 --exercise --frames 7 --capture
```

主要接口为 `Quad control / maximal reconvergence`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 计算着色器的空间导数](../116_ComputeDerivatives/README.md) · [下一例 · 分离式屏障与子组分区归约](../118_SplitBarrier/README.md)
