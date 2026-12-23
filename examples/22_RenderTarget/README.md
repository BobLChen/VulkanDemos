# 22 离屏渲染与滤镜库

[全部示例](../README.md) · [上一例](../21_Stencil/README.md) · [下一例](../23_OptimizeRenderTarget/README.md)

先渲染带贴图的小屋，再把离屏颜色作为全屏滤镜的输入。

![22 · 离屏渲染与滤镜库 · Windows](../../preview/22_RenderTarget.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![22 · 离屏渲染与滤镜库 · Android](../../preview/22_RenderTarget_Android.png)

</details>

## 工作原理

离屏渲染把三维场景先画到可采样的颜色图，再用全屏绘制处理这张图。这样亮度、卷积、折射等效果都能复用同一份场景输入。与输入附件相比，采样器可以按任意 UV 查找其他像素。

## 实现步骤

### 1. 声明离屏用途

准备颜色和深度附件。颜色图既是本轮的绘制目标，又是下一轮的采样输入，因此需要保存颜色并把最终布局设为着色器只读。深度主要供场景遮挡使用。 [RenderTargetDemo.cpp · L824–868](RenderTargetDemo.cpp#L824-L868)

### 2. 建立滤镜表

用枚举关联显示名、程序和材质。默认选中 `Normal`，先得到没有额外变形的参考画面。切换滤镜时通过同一索引查找对应的参数处理逻辑。 [RenderTargetDemo.cpp · L1007–1064](RenderTargetDemo.cpp#L1007-L1064)

### 3. 先画场景

在离屏帧缓冲中遍历材质组，提交各组网格。结束这个渲染通道后，场景颜色才可作为后处理输入，之后滤镜只需处理像素。 [RenderTargetDemo.cpp · L1127–1147](RenderTargetDemo.cpp#L1127-L1147)

### 4. 再画全屏图元

切到当前交换链图像，绑定所选滤镜的管线和描述符。全屏四边形为每个像素提供 UV，面板放到滤镜之后提交，避免界面也被扭曲。 [RenderTargetDemo.cpp · L1165–1182](RenderTargetDemo.cpp#L1165-L1182)

### 5. 跟踪球形折射

先根据宽高比修正坐标，计算它到球心的距离。半径为零或不在圆内时直接返回，圆内通过勾股关系恢复球面深度。用球面法线求折射向量，再将其投影分量映射成采样坐标。 [FilterSphereRefraction.frag · L25–35](../assets/shaders/22_RenderTarget/FilterSphereRefraction.frag#L25-L35)

```glsl
vec2 textureCoordinateToUse = vec2(textureCoordinate.x, (textureCoordinate.y * aspectRatio + 0.5 - 0.5 * aspectRatio));
float distanceFromCenter = distance(center, textureCoordinateToUse);
if (radius <= 0.0 || distanceFromCenter > radius) {
    outFragColor = vec4(0.0);
    return;
}

distanceFromCenter = distanceFromCenter / radius;

float normalizedDepth = radius * sqrt(max(0.0, 1.0 - distanceFromCenter * distanceFromCenter));
vec3 sphereNormal = normalize(vec3(textureCoordinateToUse - center, normalizedDepth));
```

## 动手验证

从 Filter 中选择不同后处理。先试亮度和对比度，再试球面折射，将 Radius 拖至最小检查边界。

**对照实验**　固定相机，依次选择普通显示、亮度和球面折射。第一种保留原图，第二种改变颜色，第三种连位置也发生变化。把半径调到零时应走提前返回分支。

**排查方法**　所有滤镜都黑时先核对颜色附件是否保存、是否已转为可采样布局。只有某一项异常时，从枚举下标追到对应材质，再核对该项参数块。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 22_RenderTarget
.\build\examples\Release\22_RenderTarget.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 22 --frames 12
```

## 关联文件

- [主程序](RenderTargetDemo.cpp)
- [早期版本的操作动画](../../preview/22_RenderTarget.gif)
- [着色器 22_RenderTarget](../assets/shaders/22_RenderTarget/)

## 单例验证

```powershell
python tools/validate_examples.py --only 22 --frames 12 --capture
```

检查 `build/validation/22_RenderTarget.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 30）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 22 --exercise --frames 36 --logs build/validation/options
```
