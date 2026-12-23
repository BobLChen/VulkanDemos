# 23 封装离屏目标与四色滤镜

[全部示例](../README.md) · [上一例](../22_RenderTarget/README.md) · [下一例](../24_EdgeDetect/README.md)

将离屏附件和渲染通道封装为 DVKRenderTarget，保留一条便于追踪的 CGA 滤镜路径。

![23 · 封装离屏目标与四色滤镜 · Windows](../../preview/23_OptimizeRenderTarget.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![23 · 封装离屏目标与四色滤镜 · Android](../../preview/23_OptimizeRenderTarget_Android.png)

</details>

## 工作原理

本例沿用 22 号的先画场景、再做后处理的顺序，把离屏帧缓冲与通道的管理交给 `DVKRenderTarget`。固定使用 CGA 四色滤镜，借此观察采样位置和有限调色板如何共同决定结果。

## 实现步骤

### 1. 组合渲染目标

创建可采样的颜色图和用于深度测试的附件，再把加载与保存策略交给渲染目标对象。后处理依赖的颜色结果要在通道结束时保留。 [OptimizeRenderTarget.cpp · L127–157](OptimizeRenderTarget.cpp#L127-L157)

### 2. 指向共享滤镜

从 22 号的资源目录装入同一对 CGA 着色器。滤镜材质将 `inputImageTexture` 绑定到本例生成的颜色图，几何阶段的原始材质无需修改。 [OptimizeRenderTarget.cpp · L235–249](OptimizeRenderTarget.cpp#L235-L249)

### 3. 封装第一次绘制

用目标对象包住场景材质与网格循环。对比 22 号手填通道和帧缓冲的代码，注意抽象之后仍有一次完整的离屏开始和结束。 [OptimizeRenderTarget.cpp · L298–312](OptimizeRenderTarget.cpp#L298-L312)

### 4. 对齐色块并抖动

将 UV 向下对齐到 320×200 网格。每个网格只取一次对应的源颜色，再根据横纵坐标奇偶选择 2×2 阈值。相邻格可在两种候选色间交替，保留暗部轮廓。 [FilterCGAColorspace.frag · L11–17](../assets/shaders/22_RenderTarget/FilterCGAColorspace.frag#L11-L17)

```glsl
vec2 sampleDivisor = vec2(1.0 / 320.0, 1.0 / 200.0);
vec2 samplePos = textureCoordinate - mod(textureCoordinate, sampleDivisor);
vec4 color = texture(inputImageTexture, samplePos);
// Ordered dithering preserves the silhouette while keeping the four CGA colors.
const float bayer[4] = float[](0.0, 2.0, 3.0, 1.0);
ivec2 cell = ivec2(floor(textureCoordinate / sampleDivisor));
float threshold = bayer[(cell.y & 1) * 2 + (cell.x & 1)];
```

### 5. 选择最近颜色

分别求当前颜色到黑、白、青、洋红的距离，取最小者输出。抖动影响选择哪种颜色，最终候选仍然只有四种。界面绘制在此后，不受四色限制。 [FilterCGAColorspace.frag · L20–50](../assets/shaders/22_RenderTarget/FilterCGAColorspace.frag#L20-L50)

## 动手验证

观察小屋的黑色背景、青色、洋红和白色阶梯。对照 22 号中相同滤镜的效果。

**对照实验**　选择 22 号的同名滤镜，保持相机相近，放大屋檐和暗墙。应能看到规则的矩形色块与交替色点。取样时避开左上角面板，否则会数出额外颜色。

**排查方法**　完全看不到小屋时，先临时直接输出输入图。原图存在就继续查量化步幅和距离比较，原图也缺失则回到离屏通道核对目标、保存操作和纹理绑定。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 23_OptimizeRenderTarget
.\build\examples\Release\23_OptimizeRenderTarget.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 23 --frames 12
```

## 关联文件

- [主程序](OptimizeRenderTarget.cpp)
- [着色器 22_RenderTarget](../assets/shaders/22_RenderTarget/)
- [FilterCGAColorspace.vert](../assets/shaders/22_RenderTarget/FilterCGAColorspace.vert)、[FilterCGAColorspace.frag](../assets/shaders/22_RenderTarget/FilterCGAColorspace.frag)
- [渲染目标](../../Engine/Monkey/Demo/DVKRenderTarget.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 23 --frames 12 --capture
```

检查 `build/validation/23_OptimizeRenderTarget.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
