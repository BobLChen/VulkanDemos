# 48 几何着色器全向阴影

[全部示例](../README.md) · [上一例](../47_DebugNormal/README.md) · [下一例](../49_SimpleTessellation/README.md)

通过几何阶段把三角形复制到点光源的六个方向。

![48 · 几何着色器全向阴影 · Windows](../../preview/48_GeometryOmniShadow.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![48 · 几何着色器全向阴影 · Android](../../preview/48_GeometryOmniShadow_Android.png)

</details>

## 工作原理

与 36 号相同，这里也把点光到表面的距离写进立方体六面。不同处在图元如何进入各面。几何着色器显式复制输入三角形，逐面修改投影和 `gl_Layer`，从而在一次分层绘制里写完六层。

## 实现步骤

### 1. 建立分层目标

颜色立方图保存浮点距离，深度立方图负责近处表面的筛选。这里明确关闭多视图，让几何阶段的层编号决定绘制去向。 [GeometryOmniShadowDemo.cpp · L191–219](GeometryOmniShadowDemo.cpp#L191-L219)

### 2. 插入几何阶段

把深度顶点、片元和几何模块装入同一管线。顶点程序向后传递位置，六套观察矩阵由几何阶段按面选择。主场景的采样逻辑无需关心六层是怎样生成的。 [GeometryOmniShadowDemo.cpp · L238–258](GeometryOmniShadowDemo.cpp#L238-L258)

### 3. 写入一个面

为三角形的每个顶点都重新写层号、投影坐标和到光源的距离。每次发射后都显式赋值，不能假定输出变量会延续到下一个顶点。三个顶点发完后结束该面。 [Depth.geom · L26–43](../assets/shaders/48_GeometryOmniShadow/Depth.geom#L26-L43)

```glsl
void GenerateLayer(vec4 pos0, vec4 pos1, vec4 pos2, int layerIndex)
{
    gl_Layer    = layerIndex;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix[layerIndex] * pos0;
    outLength   = length(uboMVP.position.xyz - pos0.xyz);
    EmitVertex();

    gl_Layer    = layerIndex;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix[layerIndex] * pos1;
    outLength   = length(uboMVP.position.xyz - pos1.xyz);
    EmitVertex();

    gl_Layer    = layerIndex;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix[layerIndex] * pos2;
    outLength   = length(uboMVP.position.xyz - pos2.xyz);
    EmitVertex();

    EndPrimitive();
```

### 4. 展开六个面

将同一组三个顶点传给 `GenerateLayer` 六次，编号从 0 到 5。每个输入三角形最多发射 18 个顶点，正好对应几何阶段声明的上限。 [Depth.geom · L46–58](../assets/shaders/48_GeometryOmniShadow/Depth.geom#L46-L58)

### 5. 验证覆盖比例

对 20 个邻近方向分别比较接收距离与遮挡距离。每次通过加一，从零开始并除以 20。Simple 则仅使用中心方向，适合确认六面寻址是否正确。 [PCFShadow.frag · L41–47](../assets/shaders/48_GeometryOmniShadow/PCFShadow.frag#L41-L47)

## 动手验证

调整 Shadow、Bias、Step 与 Light Range，再与 36 号比较点光源阴影的轮廓。

**对照实验**　在 36、48 号分别使用 Simple，固定相近的光源位置和范围，对比朝向不同面的阴影。再用 PCF，若 20 次里 12 次通过，直接光可见性应为 0.6。

**排查方法**　缺失某一面时先核对层编号与观察矩阵下标。面之间出现大片错误三角形时检查是否逐面结束图元。简单阴影正常而软阴影偏暗时，再检查累加初值与样本数。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 48_GeometryOmniShadow
.\build\examples\Release\48_GeometryOmniShadow.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 48 --frames 12
```

## 关联文件

- [主程序](GeometryOmniShadowDemo.cpp)
- [着色器 48_GeometryOmniShadow](../assets/shaders/48_GeometryOmniShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 48 --frames 12 --capture
```

检查 `build/validation/48_GeometryOmniShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 48 --exercise --frames 36 --logs build/validation/options
```
