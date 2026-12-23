# 116 计算着色器的空间导数

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/116_ComputeDerivatives/Main.comp)

指定四线程组的二维排列，让计算着色器直接计算屏幕邻域导数。由导数估计每个像素覆盖的纹理频率。

![116_ComputeDerivatives · Windows · NVIDIA GeForce RTX 4080 · `Raw`](../../preview/116_ComputeDerivatives.png)

Windows · NVIDIA GeForce RTX 4080 · `Raw`

## 工作原理

同一条环纹在相邻像素间可能跨过阈值，硬判断就会产生锯齿。先估算连续相位在一个像素内的变化量，再用这个宽度软化阈值。为了让横纵差分有屏幕空间含义，计算调用的二维编号必须对应相邻像素。

**设备准备**　`computeDerivativeGroupQuads` 让计算阶段按四个相邻调用求导。沿着色器的坐标计算检查，边界外的调用在求导前是否还参与运算。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L18) → [查询和启用特性](Demo.cpp#L21-L40) → [准备资源](Demo.cpp#L42-L60) → [录制命令](Demo.cpp#L62-L71)

## 实现步骤

### 1. 选择二维导数组

打开计算着色器导数扩展，并明确请求四线程组能力。在 `Build` 中建好存储图像接口后，用本例的计算着色器创建管线。 [Demo.cpp · L21–40](Demo.cpp#L21-L40)

### 2. 建立邻接关系

声明 `derivative_group_quadsKHR`，在 8×8 工作组内以 2×2 为单位取邻居。给像素编号加半个像素再归一化，并按宽高比校正横轴，保证圆纹比例正确。 [Main.comp · L14–21](../assets/shaders/116_ComputeDerivatives/Main.comp#L14-L21)

### 3. 从连续函数估计频率

相位由径向距离和横向正弦项叠加。`fract` 用于生成重复图案，求导则使用截断前的 `v`。`fwidth` 将两个方向差分绝对值相加，下限防止后续过渡区退化。 [Main.comp · L22–25](../assets/shaders/116_ComputeDerivatives/Main.comp#L22-L25)

```glsl
float v = length(p) * (.35 + pc.value) * 178. + sin(p.x * 24. + pc.time) * 3.;
float d = abs(fract(v) - .5);
vec2 slope = vec2(dFdx(v), dFdy(v));
float w = max(.001, fwidth(v));
```

### 4. 比较硬边和软边

硬边在 0.35 处跳变，软边在它两侧各留半个变化宽度。梯度模式把两个有符号导数偏移到以 0.5 为中心的红绿通道，用蓝通道展示变化幅度。 [Main.comp · L26–31](../assets/shaders/116_ComputeDerivatives/Main.comp#L26-L31)

```glsl
float a = pc.mode == 0 ? step(.35, d) : smoothstep(.35 - w * .5, .35 + w * .5, d);
vec3 rgb = mix(vec3(.01, .034, .09), vec3(.15, .84, .86), a);
if (pc.mode == 1)
{
    rgb = .5 + vec3(slope * 1.9, w * .63);
}
```

### 5. 限制写入

保持邻居参与前面的导数计算，最后才判断目标像素是否在图像内。这样在调度尺寸向上取整后，边缘像素仍有配对的计算调用。 [Main.comp · L32–34](../assets/shaders/116_ComputeDerivatives/Main.comp#L32-L34)

## 动手验证

在左上角用 `Mode` 切换 `Raw`、`Gradient`、`Antialiased`。

调高 Amount 后比较原始高频环与抗锯齿结果，Gradient 用颜色编码横纵方向的偏导。

**对照实验**　设横向变化为 0.12、纵向为 −0.08，得到宽度 0.20，过渡区为 0.25 到 0.45。在相同时间和参数下寻找梯度图蓝色较亮的区域，比较另外两档中这些位置的边缘。

**排查方法**　若周期交界出现异常粗线，检查是否误对 `fract(v)` 求导。若只有右端或底边不稳定，检查是否把越界返回提到了求导之前。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 116_ComputeDerivatives
.\build\examples\Release\116_ComputeDerivatives.exe
python tools/validate_examples.py --only 116 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_compute_shader_derivatives`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 子组协作矩阵乘加与逐元素校验](../115_CooperativeMatrix/README.md) · [下一例 · 四线程组投票与强制控制流汇合](../117_QuadControl/README.md)
