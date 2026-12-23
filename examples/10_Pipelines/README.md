# 10 同一网格的三条图形管线

[全部示例](../README.md) · [上一例](../9_LoadMesh/README.md) · [下一例](../11_Texture/README.md)

在三个视口中重复绘制相同几何，比较不同管线状态和着色结果。

![10 · 同一网格的三条图形管线 · Windows](../../preview/10_Pipelines.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![10 · 同一网格的三条图形管线 · Android](../../preview/10_Pipelines_Android.png)

</details>

## 工作原理

在同一张图里比较三条管线，需要控制网格、相机和旋转完全一致。动态视口负责把三次绘制分开，片元程序决定材质色，第三条管线还在光栅化前沿法线移动顶点并开启线框。

## 实现步骤

### 1. 约定公共布局

绑定 0 保存模型、观察和投影，绑定 1 保存强度。两项都对顶点阶段可见，因此同一组描述符能供三条图形管线使用。 [Pipelines.cpp · L299–325](Pipelines.cpp#L299-L325)

### 2. 选择固定状态

从相同的顶点输入和渲染通道出发，为三个视口配置不同着色器。前两条填充三角形，第三条把 `polygonMode` 改为 `LINE`，在光栅化时保留边。 [Pipelines.cpp · L259–288](Pipelines.cpp#L259-L288)

### 3. 展开线框

沿输入法线把顶点平移 `intensity` 个模型空间单位，再执行模型、观察和投影变换。这个参数直接改变线框轮廓，前两个实心模型可以作为参照。 [pipeline2.vert · L25–32](../assets/shaders/10_Pipelines/pipeline2.vert#L25-L32)

```glsl
void main()
{
    vec3 position = inPosition + inNormal * uboParam.intensity;
    gl_Position   = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix * vec4(position.xyz, 1.0);

    mat3 normalMatrix = transpose(inverse(mat3(uboMVP.modelMatrix)));
    vec3 normal = normalize(normalMatrix * inNormal.xyz);
    outNormal = normal;
```

### 4. 平分画布

每轮先计算横向起点和视口宽度，再设置视口、绑定对应管线，提交同一网格。三次绘制共享深度附件，视口互不覆盖。 [Pipelines.cpp · L190–212](Pipelines.cpp#L190-L212)

### 5. 更新参数

将自动旋转写入矩阵，将滑块写入单独的参数缓冲。材料配色来自各自的片元程序，因此改变强度不会把青色模型变成黄色。 [Pipelines.cpp · L334–346](Pipelines.cpp#L334-L346)

## 动手验证

把 Intensity 从 0 拉到 1，重点看最右侧的紫色线框。开启 AutoRotate，观察三个模型转动时鼻尖和耳朵是否同时到达侧面。

**对照实验**　暂停旋转，让三个模型保持正面。在强度为 0 时比较外形，再拉大强度，观察耳朵和额头的线框如何沿不同方向扩张。

**排查方法**　第三个视口为空时检查设备对非实心填充的支持和管线创建结果。三次绘制叠到一起时先看每轮是否重设了视口起点。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 10_Pipelines
.\build\examples\Release\10_Pipelines.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 10 --frames 12
```

## 关联文件

- [主程序](Pipelines.cpp)
- [着色器 10_Pipelines](../assets/shaders/10_Pipelines/)
- [pipeline0.vert](../assets/shaders/10_Pipelines/pipeline0.vert)、[pipeline1.vert](../assets/shaders/10_Pipelines/pipeline1.vert)、[pipeline2.vert](../assets/shaders/10_Pipelines/pipeline2.vert)、[pipeline0.frag](../assets/shaders/10_Pipelines/pipeline0.frag)、[pipeline1.frag](../assets/shaders/10_Pipelines/pipeline1.frag)、[pipeline2.frag](../assets/shaders/10_Pipelines/pipeline2.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 10 --frames 12 --capture
```

检查 `build/validation/10_Pipelines.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 10 --exercise --frames 36 --logs build/validation/options
```
