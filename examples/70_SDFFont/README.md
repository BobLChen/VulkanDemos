# 70 有符号距离场字体

[全部示例](../README.md) · [上一例](../69_TileBasedForwardRendering/README.md) · [下一例](../71_ShuffleIntrinsics/README.md)

用距离纹理绘制可调边缘、描边、发光和阴影的字符。

![70 · 有符号距离场字体 · Windows](../../preview/70_SDFFont.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![70 · 有符号距离场字体 · Android](../../preview/70_SDFFont_Android.png)

</details>

## 工作原理

有符号距离场纹理为每个采样点保存到字形边界的距离编码。片元程序只要改变判断内外的阈值和过渡宽度，就能从同一张图生成正文、描边、发光及投影。这里展示整张字形图集，适合同时比较直线、曲线和窄缝。

## 实现步骤

### 1. 准备图集与混合

把字形纹理贴到按图集比例缩放的平面上。颜色混合使用源 Alpha 和一减源 Alpha，让边缘的中间覆盖值与深色背景自然混合。 [SDFFontDemo.cpp · L159–204](SDFFontDemo.cpp#L159-L204)

### 2. 选择初始等值线

正文阈值为 0.5，描边为 0.4，发光为 0.25，正文平滑半宽为 0.02。默认从描边模式开始。阈值越低，留在轮廓外侧的可见区域通常越宽。 [SDFFontDemo.cpp · L277–288](SDFFontDemo.cpp#L277-L288)

### 3. 从距离恢复覆盖率

读取红通道，在阈值减半宽到阈值加半宽之间用 `smoothstep` 计算 Alpha。正文和描边共用原始距离，但选用不同阈值，二者之间的区域自然成为外圈。 [texture.frag · L37–45](../assets/shaders/70_SDFFont/texture.frag#L37-L45)

```glsl
float dist = texture(textureMap, inUV0).r;

vec4 sdfCol;
sdfCol.rgb = _MainColor.rgb;
sdfCol.a   = smoothstep(_DistanceMark - _SmoothDelta, _DistanceMark + _SmoothDelta, dist);

vec4 outlineCol;
outlineCol.a   = smoothstep(_OutlineDistanceMark - _SmoothDelta, _OutlineDistanceMark + _SmoothDelta, dist);
outlineCol.rgb = _OutlineColor.rgb;
```

### 4. 创建发光和投影

发光使用独立的平滑范围，让外缘缓慢消失。投影则把 UV 偏移后再采样一次，以偏移后的距离构造阴影覆盖率。注意采样坐标与画面中阴影移动的方向相反。 [texture.frag · L47–53](../assets/shaders/70_SDFFont/texture.frag#L47-L53)

### 5. 合成四种模式

Normal 直接输出正文，其他模式先选择装饰层，再按正文覆盖率混合。观察小写字母内部的孔洞最容易判断描边是否过宽。 [texture.frag · L55–74](../assets/shaders/70_SDFFont/texture.frag#L55-L74)

## 动手验证

在 Type 中依次选择 Normal、Outline、Glow 和 Shadow。调整 Distance、Smooth 及对应颜色，检查小字号和大字号边缘。

**对照实验**　保持正文阈值 0.5 和平滑半宽 0.02。距离值为 0.48、0.50、0.52 时，覆盖率分别约为 0、0.5、1。将描边阈值逐渐调近正文阈值，描边应该变窄。

**排查方法**　字母整体变粗时先核对距离阈值。边缘闪烁时保留一个正的平滑宽度，避免 `smoothstep` 的上下界相同。阴影方向反了则逐项检查 X、Y 偏移的符号。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 70_SDFFont
.\build\examples\Release\70_SDFFont.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 70 --frames 12
```

## 关联文件

- [主程序](SDFFontDemo.cpp)
- [早期版本的操作动画](../../preview/70_SDFFont.gif)
- [着色器 70_SDFFont](../assets/shaders/70_SDFFont/)
- [texture.vert](../assets/shaders/70_SDFFont/texture.vert)、[texture.frag](../assets/shaders/70_SDFFont/texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 70 --frames 12 --capture
```

检查 `build/validation/70_SDFFont.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Type`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 70 --exercise --frames 36 --logs build/validation/options
```
