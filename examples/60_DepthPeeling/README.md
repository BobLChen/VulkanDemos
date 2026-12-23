# 60 深度剥离透明合成

[全部示例](../README.md) · [上一例](../59_MotionBlur/README.md) · [下一例](../61_CPURayTracing/README.md)

分层捕获透明模型的前后表面，观察重叠几何的合成顺序。

![60 · 深度剥离透明合成 · Windows](../../preview/60_DepthPeeling.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![60 · 深度剥离透明合成 · Android](../../preview/60_DepthPeeling_Android.png)

</details>

## 工作原理

透明表面可在同一像素上前后交错，按物体整体排序无法保证每个像素都正确。深度剥离反复画透明网格，每遍仅保留比前一层更远、又在不透明背景之前的最近片元。最后按从远到近的顺序进行透明合成。

## 实现步骤

### 1. 把空位置清成透明

每层保留独立颜色图，清屏时四个分量都设为零。否则没有龙身的地方也会带上不透明的黑色。两张深度图交替充当前一层输入与当前层目标。 [DepthPeelingDemo.cpp · L164–201](DepthPeelingDemo.cpp#L164-L201)

### 2. 设置两道深度限制

每个材质都能读取不透明场景深度。第 1 遍没有更近的透明层，第 2 遍开始读取上一遍留下的深度。关闭面剔除以便继续找到龙身背面的交点。 [DepthPeelingDemo.cpp · L313–343](DepthPeelingDemo.cpp#L313-L343)

### 3. 在同一个像素剥离

用 `gl_FragCoord` 读取当前像素位置和深度。先排除不透明表面之后的片元，再排除深度不大于上一层加 Bias 的片元。硬件深度测试从剩下的候选里选最近者。 [peel.frag · L18–25](../assets/shaders/60_DepthPeeling/peel.frag#L18-L25)

```glsl
ivec2 pixel = ivec2(gl_FragCoord.xy);
float depth = gl_FragCoord.z;
if (depth >= texelFetch(opaqueDepth, pixel, 0).r) discard;
if (uboParam.layer.x >= 1.0 && depth <= texelFetch(peelMap, pixel, 0).r + uboParam.layer.y) discard;

float facing = abs(normalize(inNormal).z);
vec3 tint = mix(vec3(0.09, 0.93, 0.94), vec3(0.73, 0.38, 1.0), uboParam.layer.x / 4.0);
outFragColor = vec4(tint * (1.2 - 0.62 * facing) + 0.18 * pow(1.0 - facing, 3.0), 0.4);
```

### 4. 固定执行五层

先绘制不透明网格底图，再按 0 到 4 的顺序绘制透明龙。层编号随参数传入，近层偏青，深层逐渐偏紫。一个像素有更多交点时，超出的部分不会参与。 [DepthPeelingDemo.cpp · L566–572](DepthPeelingDemo.cpp#L566-L572)

### 5. 从远到近合成

从底图颜色开始，用第 4 层到第 0 层的 Alpha 逐次混合。每次都把前面已经合成的 RGB 当作底色，空层 Alpha 为零，因而不会改变结果。 [combine.frag · L33–42](../assets/shaders/60_DepthPeeling/combine.frag#L33-L42)

```glsl
if (uboParam.layer.z < 1) {
    // Straight alpha. Missing fragments were cleared to transparent black.
    vec3 rgb = pixelColor.rgb;
    rgb = mix(rgb, peel4Color.rgb, peel4Color.a);
    rgb = mix(rgb, peel3Color.rgb, peel3Color.a);
    rgb = mix(rgb, peel2Color.rgb, peel2Color.a);
    rgb = mix(rgb, peel1Color.rgb, peel1Color.a);
    rgb = mix(rgb, peel0Color.rgb, peel0Color.a);
    finalColor = vec4(rgb, 1.0);
}
```

## 动手验证

把 Debug 设为 0 查看合成结果，1 查看底图，2 到 6 分别检查五个剥离层。轻微改变 Bias，检查轮廓处的重复表面或缺口。

**对照实验**　两个透明片元的 Alpha 都为 0.4 时，近层占 0.4，远层占 0.24，剩余网格底图占 0.36。用 Debug 分别查看前两层，再回到 0 观察底图在重叠区域的衰减。

**排查方法**　同一层轮廓重复时稍微提高 Bias，漏掉很薄的结构时再降低。龙身外整幅图变暗时优先检查透明层的清除 Alpha 和合成次序。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 60_DepthPeeling
.\build\examples\Release\60_DepthPeeling.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 60 --frames 12
```

## 关联文件

- [主程序](DepthPeelingDemo.cpp)
- [着色器 60_DepthPeeling](../assets/shaders/60_DepthPeeling/)
- [combine.vert](../assets/shaders/60_DepthPeeling/combine.vert)、[obj.vert](../assets/shaders/60_DepthPeeling/obj.vert)、[peel.vert](../assets/shaders/60_DepthPeeling/peel.vert)、[combine.frag](../assets/shaders/60_DepthPeeling/combine.frag)、[obj.frag](../assets/shaders/60_DepthPeeling/obj.frag)、[peel.frag](../assets/shaders/60_DepthPeeling/peel.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 60 --frames 12 --capture
```

检查 `build/validation/60_DepthPeeling.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 6）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 60 --exercise --frames 36 --logs build/validation/options
```
