# 24 基于法线的边缘检测

[全部示例](../README.md) · [上一例](../23_OptimizeRenderTarget/README.md) · [下一例](../25_Bloom/README.md)

在屏幕空间比较相邻像素的表面方向，提取小屋的轮廓和折角。

![24 · 基于法线的边缘检测 · Windows](../../preview/24_EdgeDetect.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![24 · 基于法线的边缘检测 · Android](../../preview/24_EdgeDetect_Android.png)

</details>

## 工作原理

屋檐和墙面相接处的材质颜色可能很接近，但表面朝向突变。利用相邻单位法线的点积可以度量这种变化。四个方向各贡献一个差异值，累加后便能把几何折线从纹理花纹中分离出来。

## 实现步骤

### 1. 准备两张颜色附件

一张保存场景颜色，一张保存编码法线，另用深度附件决定最终可见表面。两张图的尺寸与投影一致，方便按相同 UV 对照。 [EdgeDetectDemo.cpp · L154–197](EdgeDetectDemo.cpp#L154-L197)

### 2. 输出颜色和方向

将采样后的材质颜色和法线分别写到两个输出。将法线分量加一再除以二，写入无符号图像时保留正负方向。 [obj.frag · L15–21](../assets/shaders/24_EdgeDetect/obj.frag#L15-L21)

### 3. 连接后处理

输入 `diffuseTexture` 供调试着色，`normalsTexture` 负责边缘测量。把实际图像宽高传给滤镜，用来把一个像素的步长转换成 UV 增量。 [EdgeDetectDemo.cpp · L275–290](EdgeDetectDemo.cpp#L275-L290)

### 4. 比较四邻域

先把中心与邻居的法线乘二减一。取上下左右各一像素，点积限制到零到一，累加一减点积。方向相似时贡献接近零，互相垂直时贡献接近一。 [NormalEdge.frag · L26–39](../assets/shaders/24_EdgeDetect/NormalEdge.frag#L26-L39)

```glsl
vec4 oriNormal = texture(normalsTexture, inUV0);
oriNormal = oriNormal * 2 - 1;

vec4 sum = vec4(0);
for (int i = 0; i < 4; ++i)
{
    vec4 dstNormal = texture(normalsTexture, inUV0 + PixelKernel[i] / param.size.xy);
    dstNormal = dstNormal * 2 - 1;

    float odotd = dot(oriNormal.xyz, dstNormal.xyz);
    odotd = min(odotd, 1.0);
    odotd = max(odotd, 0.0);
    sum += 1.0 - odotd;
}
```

### 5. 切换观察方式

正常分支把差异映射为深蓝背景上的青色轮廓。Debug 分支将边缘强度乘原始漫反射颜色，因此可看到边缘来自哪种材质。 [NormalEdge.frag · L41–47](../assets/shaders/24_EdgeDetect/NormalEdge.frag#L41-L47)

## 动手验证

勾选 Debug，在青色线稿和带材质色的边缘之间切换。重点看屋脊、窗框与外轮廓，观察同一平面内部的花纹是否也留下了线条。

**对照实验**　假设中心与四个邻居都同向，四项之和为 0。让其中一个邻居与中心垂直，和变为 1。两块平行且深度不同的面可能没有边线，试着解释原因。

**排查方法**　线条宽度随窗口尺寸异常变化时，检查像素核除数是否为实际纹理尺寸。若整个平面都在发亮，检查是否漏掉了解码或归一化。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 24_EdgeDetect
.\build\examples\Release\24_EdgeDetect.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 24 --frames 12
```

## 关联文件

- [主程序](EdgeDetectDemo.cpp)
- [着色器 24_EdgeDetect](../assets/shaders/24_EdgeDetect/)
- [NormalEdge.vert](../assets/shaders/24_EdgeDetect/NormalEdge.vert)、[obj.vert](../assets/shaders/24_EdgeDetect/obj.vert)、[NormalEdge.frag](../assets/shaders/24_EdgeDetect/NormalEdge.frag)、[obj.frag](../assets/shaders/24_EdgeDetect/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 24 --frames 12 --capture
```

检查 `build/validation/24_EdgeDetect.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 24 --exercise --frames 36 --logs build/validation/options
```
