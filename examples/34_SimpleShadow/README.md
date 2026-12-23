# 34 基础阴影映射

[全部示例](../README.md) · [上一例](../33_InstanceDraw/README.md) · [下一例](../35_PCFShadow/README.md)

从光源位置生成深度纹理，在主相机绘制时判断表面是否被遮挡。

![34 · 基础阴影映射 · Windows](../../preview/34_SimpleShadow.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![34 · 基础阴影映射 · Android](../../preview/34_SimpleShadow_Android.png)

</details>

## 工作原理

光源能看到的最近表面决定了谁会被照亮。先从光源出发渲染深度，再把主相机看到的每个表面点投影到同一张深度图。表面点若比记录值远，说明光线到达它之前已遇到遮挡。

## 实现步骤

### 1. 设置光源视角

从光源位置看向原点，构造逆变换得到观察矩阵。此例采用 75 度透视投影，近远裁面分别为 100 和 1500。矩阵会供深度绘制和主场景投影共同使用。 [SimpleShadowDemo.cpp · L378–386](SimpleShadowDemo.cpp#L378-L386)

### 2. 创建深度目标

让深度图既可作为深度附件写入，也能在下一次着色时采样。深度通道结束时保留最近值。右上角的预览也使用这张图。 [SimpleShadowDemo.cpp · L169–187](SimpleShadowDemo.cpp#L169-L187)

### 3. 先画遮挡者

在阴影目标中提交场景网格，让深度测试留下最靠近光源的表面。结束离屏通道后再进入主相机的渲染通道，避免一边写入一边采样。 [SimpleShadowDemo.cpp · L302–330](SimpleShadowDemo.cpp#L302-L330)

### 4. 转到纹理坐标

世界位置左乘光源的观察与投影矩阵，除以齐次分量。将 XY 映射到零到一并翻转 Y，Z 保留用于与深度图直接比较。 [obj.vert · L31–37](../assets/shaders/34_SimpleShadow/obj.vert#L31-L37)

```glsl
vec4 worldPos   = uboMVP.modelMatrix * vec4(inPosition.xyz, 1.0);
vec4 shadowProj = lightMVP.projectionMatrix * lightMVP.viewMatrix * worldPos;
outShadowCoord.xyz = shadowProj.xyz / shadowProj.w;
// [-1, 1] -> [0, 1]
outShadowCoord.xy = outShadowCoord.xy * 0.5 + 0.5;
// flip y
outShadowCoord.y = 1.0 - outShadowCoord.y;
```

### 5. 设置阴影明暗

被测深度先减 0.0001，再与查到的深度比较。遮挡时将直接光系数降到 0.5，环境光单独保留。这个分支只有两个明暗等级，因此边界较硬。 [obj.frag · L26–38](../assets/shaders/34_SimpleShadow/obj.frag#L26-L38)

## 动手验证

打开 Auto Spin，观察地面阴影与右上角深度预览的对应关系，留意物体和地面接触处。

**对照实验**　假设深度图为 0.6。片元深度 0.60005 减去偏移后为 0.59995，仍受光。改成 0.601 时就会落入阴影。比较这两种结果与接触处的亮暗关系。

**排查方法**　阴影方向上下颠倒时检查 Y 轴映射。接触处出现条纹时看深度偏移与裁面跨度。右上角为增强可见性缩放了深度显示范围，不能直接把颜色当成原始数值。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 34_SimpleShadow
.\build\examples\Release\34_SimpleShadow.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 34 --frames 12
```

## 关联文件

- [主程序](SimpleShadowDemo.cpp)
- [着色器 34_SimpleShadow](../assets/shaders/34_SimpleShadow/)
- [Debug.vert](../assets/shaders/34_SimpleShadow/Debug.vert)、[Depth.vert](../assets/shaders/34_SimpleShadow/Depth.vert)、[obj.vert](../assets/shaders/34_SimpleShadow/obj.vert)、[Debug.frag](../assets/shaders/34_SimpleShadow/Debug.frag)、[Depth.frag](../assets/shaders/34_SimpleShadow/Depth.frag)、[obj.frag](../assets/shaders/34_SimpleShadow/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 34 --frames 12 --capture
```

检查 `build/validation/34_SimpleShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 34 --exercise --frames 36 --logs build/validation/options
```
