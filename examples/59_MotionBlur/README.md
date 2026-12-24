# 59 速度缓冲与运动模糊

[全部示例](../README.md) · [上一例](../58_Imposter/README.md) · [下一例](../60_DepthPeeling/README.md)

通过相邻帧的变换估计屏幕速度，让风车叶片沿运动方向产生模糊。

![59 · 速度缓冲与运动模糊 · Windows](../../preview/59_MotionBlur.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![59 · 速度缓冲与运动模糊 · Android](../../preview/59_MotionBlur_Android.png)

1600 × 720 真机回读，`Motion Blur` 已开启。对比左侧风车的叶尖与静止的屋顶，再看两侧山脊上方的天空是否覆盖至屏幕边缘。

</details>

## 工作原理

物体在这一帧和上一帧投影到不同的屏幕位置，二者之差就是屏幕速度。场景先输出颜色与二维速度，后处理再沿速度反方向采样。旋转叶片适合验证物体运动，静止房屋适合验证相机运动。

## 实现步骤

### 1. 保留历史变换

先看[初始化顺序](MotionBlurDemo.cpp#L42-L47)。模型里的天空是一张有限大小的平面。手机横屏比原来的 1400 × 900 画面更宽，直接沿用这块平面会在两侧露出清屏色。[FitSkyToViewport](MotionBlurDemo.cpp#L401-L423) 只放大下标为 8 的天空网格，保持风车和相机不变。要先调整模型再记录初始变换，避免第一帧把背景缩放当成运动。

为每个网格保存模型、观察和投影矩阵。每帧先旋转叶片，再绘制和呈现，最后覆盖历史，确保计算期间旧矩阵仍然可用。 [MotionBlurDemo.cpp · L391–399](MotionBlurDemo.cpp#L391-L399)

### 2. 绑定同一个网格的两帧数据

把当前节点全局矩阵和相机矩阵写到 `uboMVP`，把相同下标的历史记录写入 `uboPrevMVP`。不能让所有部件共用一份历史模型矩阵。 [MotionBlurDemo.cpp · L283–300](MotionBlurDemo.cpp#L283-L300)

### 3. 计算屏幕速度

对同一顶点分别乘两帧完整的矩阵链。各自除以自己的 w，将 XY 相减后除以二，得到纹理空间尺度的位移。若前后都用了本帧模型矩阵，相机静止时叶片速度就会消失。 [obj.vert · L42–51](../assets/shaders/59_MotionBlur/obj.vert#L42-L51)

```glsl
currPosition = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix * vec4(inPosition.xyz, 1.0);
prevPosition = uboPrevMVP.projectionMatrix * uboPrevMVP.viewMatrix * uboPrevMVP.modelMatrix * vec4(inPosition.xyz, 1.0);

gl_Position  = currPosition;

currPosition /= currPosition.w;
prevPosition /= prevPosition.w;

vec2 velocity = currPosition.xy - prevPosition.xy;
velocity /= 2.0;
```

### 4. 保存带符号位移

把颜色和速度作为两张平行附件。速度使用双通道半精度浮点格式，能保存正负方向。片元阶段的透明裁剪也影响速度输出，避免给风车镂空处写入运动。 [MotionBlurDemo.cpp · L143–170](MotionBlurDemo.cpp#L143-L170)

### 5. 沿轨迹积累

校正纹理 Y 轴方向并反向取样，对正负位移都设上限。将 15 个位置的原图颜色求平均。关闭开关时直接显示原图，保持同样的相机与模型更新。 [combine.frag · L19–41](../assets/shaders/59_MotionBlur/combine.frag#L19-L41)

## 动手验证

固定相机，切换 Motion Blur 并改变 Speed。叶片尖端应比转轴附近更模糊，房屋在静止相机下仍然清楚。移动相机后再观察静态背景。

**对照实验**　假设某顶点两帧的归一化横坐标分别为 0.2 和 0.3，速度纹理应记录 0.05。后处理放大两倍并朝历史位置采样，最大横向采样范围约为 0.1。

**排查方法**　只有相机移动才出现拖影时，检查上一帧模型矩阵是否真的参与。第一帧全屏拖影时，检查历史是否在模型加载完毕之后初始化。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 59_MotionBlur
.\build\examples\Release\59_MotionBlur.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 59 --frames 12
```

## 关联文件

- [主程序](MotionBlurDemo.cpp)
- [早期版本的操作动画](../../preview/59_MotionBlur.gif)
- [着色器 59_MotionBlur](../assets/shaders/59_MotionBlur/)
- [combine.vert](../assets/shaders/59_MotionBlur/combine.vert)、[obj.vert](../assets/shaders/59_MotionBlur/obj.vert)、[combine.frag](../assets/shaders/59_MotionBlur/combine.frag)、[obj.frag](../assets/shaders/59_MotionBlur/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 59 --frames 12 --capture
```

检查 `build/validation/59_MotionBlur.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
