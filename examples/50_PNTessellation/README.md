# 50 PN 三角形曲面细分

[全部示例](../README.md) · [上一例](../49_SimpleTessellation/README.md) · [下一例](../51_Pick/README.md)

利用原始三角形的顶点和法线生成更平滑的曲面。

![50 · PN 三角形曲面细分 · Windows](../../preview/50_PNTessellation.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![50 · PN 三角形曲面细分 · Android](../../preview/50_PNTessellation_Android.png)

</details>

## 工作原理

只有增加分段数时，新顶点仍然可以落在原来那块平面上。PN 三角形用顶点位置和法线推断边缘弯曲方向，构造三次位置曲面和较低阶的法线插值。再用细分坐标对曲面求值，轮廓才会随弯曲发生改变。

## 实现步骤

### 1. 分离密度和形状

Level0 传入细分等级，决定生成多少采样点。Level1 是线性位置和曲面位置的混合系数。默认值分别是 3 和 1，这样能直接观察曲面结果。 [PNTessellationDemo.cpp · L100–111](PNTessellationDemo.cpp#L100-L111)

### 2. 计算边的投影

对一条从顶点 i 指向 j 的边，求它沿端点法线的投影。利用该值去掉垂直于切平面的分量，令靠近端点的曲面沿给定切面离开。 [Simple.tesc · L45–56](../assets/shaders/50_PNTessellation/Simple.tesc#L45-L56)

### 3. 构造位置控制点

三条边分别从两个端点出发计算，得到六个边控制点。利用边控制点平均值和原三角形中心推导内部控制点，加上三个原顶点，一共有十个位置控制点。 [Simple.tesc · L74–90](../assets/shaders/50_PNTessellation/Simple.tesc#L74-L90)

### 4. 生成法线与密度

根据两端法线和边方向计算法线控制量。三个调用分别设置三条外边的等级，由调用 0 额外写入内部等级，得到一致的分段密度。 [Simple.tesc · L92–101](../assets/shaders/50_PNTessellation/Simple.tesc#L92-L101)

### 5. 对曲面求值

用重心坐标的三次项、边混合项和内部三重乘积计算 `pnPos`，再与平面插值位置 `barPos` 混合。系数等于 1 时完全使用曲面，大于 1 时会外推并夸张弯曲。 [Simple.tese · L91–104](../assets/shaders/50_PNTessellation/Simple.tese#L91-L104)

```glsl
vec3 pnPos  = gl_in[0].gl_Position.xyz * uvwCubed[2]
            + gl_in[1].gl_Position.xyz * uvwCubed[0]
            + gl_in[2].gl_Position.xyz * uvwCubed[1]
            + b210 * uvwSquared[2] * gl_TessCoord[0]
            + b120 * uvwSquared[0] * gl_TessCoord[2]
            + b201 * uvwSquared[2] * gl_TessCoord[1]
            + b021 * uvwSquared[0] * gl_TessCoord[1]
            + b102 * uvwSquared[1] * gl_TessCoord[2]
            + b012 * uvwSquared[1] * gl_TessCoord[0]
            + b111 * 6.0 * gl_TessCoord[0] * gl_TessCoord[1] * gl_TessCoord[2];

// final position and normal
vec3 finalPos = (1.0 - tessParam.level.y) * barPos + tessParam.level.y * pnPos;
 gl_Position   = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix * vec4(finalPos,1.0);
```

## 动手验证

调整 Level0 和 Level1，重点比较角色头部和手臂的外轮廓，以及共享边上的连续性。

**对照实验**　保持 Level1 为 1，把 Level0 从 1 增加到 5，看头部边缘的分段。固定等级为 5，再把 Level1 从 0.1 调至 1，比较顶点数量相同时轮廓的弯曲程度。

**排查方法**　边界裂开时检查两块补丁是否对共享端点使用了同一组位置和法线。表面过度膨胀时先把混合系数恢复为 1，排除外推影响。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 50_PNTessellation
.\build\examples\Release\50_PNTessellation.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 50 --frames 12
```

## 关联文件

- [主程序](PNTessellationDemo.cpp)
- [早期版本的操作动画](../../preview/50_PNTessellation.gif)
- [着色器 50_PNTessellation](../assets/shaders/50_PNTessellation/)
- [Simple.vert](../assets/shaders/50_PNTessellation/Simple.vert)、[Simple.frag](../assets/shaders/50_PNTessellation/Simple.frag)、[Simple.tesc](../assets/shaders/50_PNTessellation/Simple.tesc)、[Simple.tese](../assets/shaders/50_PNTessellation/Simple.tese)

## 单例验证

```powershell
python tools/validate_examples.py --only 50 --frames 12 --capture
```

检查 `build/validation/50_PNTessellation.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
