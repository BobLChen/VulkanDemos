# 49 三种细分域的线框

[全部示例](../README.md) · [上一例](../48_GeometryOmniShadow/README.md) · [下一例](../50_PNTessellation/README.md)

用独立视口比较三角形、四边形和等值线细分。

![49 · 三种细分域的线框 · Windows](../../preview/49_SimpleTessellation.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![49 · 三种细分域的线框 · Android](../../preview/49_SimpleTessellation_Android.png)

</details>

## 工作原理

曲面细分分成三步。控制着色器给出细分等级，固定功能单元在参数域生成坐标，求值着色器把坐标还原为空间位置。三个视口复用同一组滑块，但三角形、四边形和等值线对分量的解释不同。

## 实现步骤

### 1. 匹配控制点数

为三个域分别建立补丁列表管线。三角形每个补丁有三个控制点，四边形和本例的等值线使用四个。线框模式用于直接显示生成的边。 [SimpleTessellationDemo.cpp · L171–237](SimpleTessellationDemo.cpp#L171-L237)

### 2. 设置内外等级

将控件值写到补丁内外等级，并把各自的输入位置传给求值阶段。三角域使用三个外等级和一个内等级，四边形域使用四个外等级和两个内等级。 [SimpleTri.tesc · L23–34](../assets/shaders/49_SimpleTessellation/SimpleTri.tesc#L23-L34)

### 3. 读取重心坐标

三角域的三个坐标之和为 1。按这三个数加权控制点即可得到平面内的位置，随后执行相机变换。任一权重为零时，新顶点位于对应的对边上。 [SimpleTri.tese · L19–25](../assets/shaders/49_SimpleTessellation/SimpleTri.tese#L19-L25)

```glsl
void main()
{
    gl_Position = (gl_TessCoord.x * gl_in[0].gl_Position) + (gl_TessCoord.y * gl_in[1].gl_Position) + (gl_TessCoord.z * gl_in[2].gl_Position);
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix * gl_Position;

    outColor = gl_TessCoord.xyz;
}
```

### 4. 插值四边形

使用两个参数对两组相对的边分别插值，再沿另一轴插值两个中间结果。和三角域相比，生成的顶点沿两个参数方向排成网格。 [SimpleQuad.tese · L19–29](../assets/shaders/49_SimpleTessellation/SimpleQuad.tese#L19-L29)

### 5. 生成成组线段

在等值线域中，第一个外等级控制线数，第二个控制每条线的细分。X 决定在线上的位置，Y 区分各条线。内部等级不会额外生成三角形。 [SimpleIso.tese · L19–28](../assets/shaders/49_SimpleTessellation/SimpleIso.tese#L19-L28)

## 动手验证

先调 LevelOuter，再调 LevelInner。比较右上角三角形、左下角四边形和右下角等值线的变化。

**对照实验**　把四个外等级都设为 1，单独增大内部等级，留意右下等值线是否保持不变。再单独改第一个外等级，数一数线条数量与补丁边界分段的变化。

**排查方法**　一个视口消失时先核对每补丁控制点数、求值域和传入顶点顺序。相邻补丁有裂缝时，检查共享边两侧对应的外等级是否相同。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 49_SimpleTessellation
.\build\examples\Release\49_SimpleTessellation.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 49 --frames 12
```

## 关联文件

- [主程序](SimpleTessellationDemo.cpp)
- [着色器 49_SimpleTessellation](../assets/shaders/49_SimpleTessellation/)

目录还保留历史文件 `Simple.tesc.spv`，仓库中没有对应的 GLSL 源文件。当前示例不加载该文件，重编着色器时也不依赖它。

## 单例验证

```powershell
python tools/validate_examples.py --only 49 --frames 12 --capture
```

检查 `build/validation/49_SimpleTessellation.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
