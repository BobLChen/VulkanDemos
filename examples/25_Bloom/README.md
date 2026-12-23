# 25 亮区提取和泛光

[全部示例](../README.md) · [上一例](../24_EdgeDetect/README.md) · [下一例](../26_SkeletonMatrix4x4/README.md)

将高亮区域缩小并模糊，再与原始场景合成。

![25 · 亮区提取和泛光 · Windows](../../preview/25_Bloom.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![25 · 亮区提取和泛光 · Android](../../preview/25_Bloom_Android.png)

</details>

## 工作原理

泛光只让亮像素把能量扩散到周围，原图的暗部细节仍由全分辨率场景提供。这里先缩小图像并提取亮部，再做横向和纵向两遍模糊，最后将模糊后的光晕加回原图。

## 实现步骤

### 1. 分配三张工作图

保存一张完整的场景颜色图，另建两张宽高各约为四分之一的图。低分辨率单图只需约十六分之一的像素，适合处理低频光晕。 [BloomDemo.cpp · L149–213](BloomDemo.cpp#L149-L213)

### 2. 求亮部信号

将中心和上下左右五个颜色相加后平均，用亮度系数做点积并减去 Bright 阈值。较高的阈值让进入模糊阶段的有效亮区变少。 [downsample.frag · L18–27](../assets/shaders/25_Bloom/downsample.frag#L18-L27)

```glsl
vec2 size  = 4.0 * param.size.xy;
vec4 color = texture(diffuseTexture, inUV0);
color += texture(diffuseTexture, inUV0 + vec2(-1.0 / size.x, 0));
color += texture(diffuseTexture, inUV0 + vec2( 1.0 / size.x, 0));
color += texture(diffuseTexture, inUV0 + vec2(0, -1.0 / size.y));
color += texture(diffuseTexture, inUV0 + vec2(0,  1.0 / size.y));
color /= 5.0;

float luminance = dot(color.rgb, W);
outFragColor = vec4(vec3(luminance - param.size.w), color.a);
```

### 3. 分离卷积

横向按给定权重累加 13 次采样，纵向程序改用垂直方向。在相同的可分离核下，每个低分辨率输出可由两组 13 次采样得到，直接二维卷积则需 169 次。 [BlurH.frag · L50–61](../assets/shaders/25_Bloom/BlurH.frag#L50-L61)

### 4. 交替读写两张图

亮度先写入小图 0，横向模糊读取 0 并写入 1，纵向模糊再读 1 写回 0。每次都把上一遍结束后的结果作为下一遍输入，避免读写同一附件。 [BloomDemo.cpp · L461–492](BloomDemo.cpp#L461-L492)

### 5. 合成并控制过曝

对小图结果放大并加入暖色权重，与原始颜色相加。指数映射使高亮逐渐接近显示上限，避免相加后直接截断造成大片纯白。 [combine.frag · L10–16](../assets/shaders/25_Bloom/combine.frag#L10-L16)

## 动手验证

分别改变 Bright 与 BlurStep，观察亮部范围和扩散半径。检查暗部边缘是否被过度提亮。

**对照实验**　先把 BlurStep 固定为 1，只降低 Bright，观察盔甲和武器上新增的亮区。随后保持阈值不动，把步长调到 2，比较光晕向暗背景延伸的宽度。

**排查方法**　画面整体模糊时检查合成阶段是否仍绑定全分辨率原图。只有横向拖影时，核对纵向材质的输入是图 1，最终合成的滤镜输入应回到图 0。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 25_Bloom
.\build\examples\Release\25_Bloom.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 25 --frames 12
```

## 关联文件

- [主程序](BloomDemo.cpp)
- [着色器 25_Bloom](../assets/shaders/25_Bloom/)

## 单例验证

```powershell
python tools/validate_examples.py --only 25 --frames 12 --capture
```

检查 `build/validation/25_Bloom.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
