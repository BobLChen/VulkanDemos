# 18 延迟着色与位置附件

[全部示例](../README.md) · [上一例](../17_InputAttachments/README.md) · [下一例](../19_OptimizeDeferredShading/README.md)

将小屋几何信息写入 G-buffer，再由全屏绘制计算多光源照明。

![18 · 延迟着色与位置附件 · Windows](../../preview/18_DeferredShading.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![18 · 延迟着色与位置附件 · Android](../../preview/18_DeferredShading_Android.png)

</details>

## 工作原理

延迟着色把可见表面和照亮表面分开处理。第一个子通道为每个可见像素留下颜色、法线和世界位置，第二个子通道再用这些值计算 64 盏点光。灯光变多时主要增加全屏阶段的工作量。

## 实现步骤

### 1. 准备几何缓冲

除颜色和深度外，法线和位置都用四分量半精度浮点附件。浮点能保存有符号方向和超出零到一的位置。每多一个这样的附件，每个像素的名义存储就增加 8 字节。 [DeferredShading.cpp · L150–209](DeferredShading.cpp#L150-L209)

### 2. 写入可见表面

把法线归一化，写入世界位置，并使用白色作为本例底色。颜色的 Alpha 设为 1，让后续阶段可将真实表面与未覆盖的背景区分开。 [obj.frag · L10–16](../assets/shaders/18_DeferredShading/obj.frag#L10-L16)

```glsl
void main()
{
    vec3 normal = normalize(inNormal);
    outNormal    = vec4(normal, 1.0);
    outFragColor = vec4(1.0, 1.0, 1.0, 1.0);
    outPosition  = vec4(inPosition, 1.0);
}
```

### 3. 移动点光

根据初始位置、方向和随时间变化的偏移更新灯的位置，再将整组数据写入统一缓冲。颜色与半径决定每盏灯影响哪一片区域。 [DeferredShading.cpp · L388–402](DeferredShading.cpp#L388-L402)

### 4. 绑定本帧输入

让四个输入资源指向与当前交换链索引匹配的附件。照明程序直接读取前三项，位置已由几何阶段提供，因此不需要利用深度反算。 [DeferredShading.cpp · L594–614](DeferredShading.cpp#L594-L614)

### 5. 按像素积累光照

先跳过没有几何覆盖的背景。对每盏灯计算从表面指向光源的向量、距离和余弦项。把衰减后的彩色贡献加到环境色，最后压缩高亮，避免亮区饱和。 [quad.frag · L31–55](../assets/shaders/18_DeferredShading/quad.frag#L31-L55)

## 动手验证

点击 Random 改变灯光分布，检查同一位置的墙面和屋顶是否呈现不同明暗。

**对照实验**　取半径 100 的光源，查看衰减函数。距离 75 以内保留全部强度，达到 100 后贡献归零。把观察点移到中间的 87.5，平滑衰减应约为 0.5。

**排查方法**　灯光随相机漂移时，确认位置和灯光都在世界空间。灯光只照到背景时，检查清屏 Alpha 和几何阶段写入的 Alpha 是否确实不同。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 18_DeferredShading
.\build\examples\Release\18_DeferredShading.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 18 --frames 12
```

## 关联文件

- [主程序](DeferredShading.cpp)
- [着色器 18_DeferredShading](../assets/shaders/18_DeferredShading/)
- [obj.vert](../assets/shaders/18_DeferredShading/obj.vert)、[quad.vert](../assets/shaders/18_DeferredShading/quad.vert)、[obj.frag](../assets/shaders/18_DeferredShading/obj.frag)、[quad.frag](../assets/shaders/18_DeferredShading/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 18 --frames 12 --capture
```

检查 `build/validation/18_DeferredShading.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
