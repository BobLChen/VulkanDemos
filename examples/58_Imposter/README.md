# 58 多视角替身纹理

[全部示例](../README.md) · [上一例](../57_GodRay/README.md) · [下一例](../59_MotionBlur/README.md)

用预先绘制的多视角图集近似三维模型，降低主场景的几何开销。

![58 · 多视角替身纹理 · Windows](../../preview/58_Imposter.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![58 · 多视角替身纹理 · Android](../../preview/58_Imposter_Android.png)

</details>

## 工作原理

多视角替身用一张始终面向相机的四边形代替复杂网格。为了使轮廓能随视角变化，先从多个方向渲染原模型并写入图集。运行时根据相机方向选择一个格子，读取颜色和法线重新计算照明。

## 实现步骤

### 1. 准备图集

分别给颜色与法线准备 4096×4096 的存储。每个方向都用相同的画幅和中心。按 16×16 格划分后，单幅视图分辨率为 256×256。 [ImposterDemo.cpp · L111–146](ImposterDemo.cpp#L111-L146)

### 2. 采样观察方向

俯仰覆盖 180 度，方位覆盖 360 度。行列编号都加 0.5，使采样落在每个角度区间中心。把球坐标换成相机位置后让它朝向模型中心。 [ImposterDemo.cpp · L251–268](ImposterDemo.cpp#L251-L268)

```cpp
for (int32 i = 0; i < m_TileCount; ++i)
{
    const float tiltAngle = 90.0f - (i + 0.5f) * maxTileAngle / m_TileCount;

    for (int32 j = 0; j < m_TileCount; ++j)
    {
        const float panAngle = -(j + 0.5f) * 360.0f / m_TileCount;

        Vector3 target;
        target.x = lookAt.x + distance * MMath::Sin(panAngle * DEGREES_TO_RADIANS) * MMath::Cos(tiltAngle * DEGREES_TO_RADIANS);
        target.z = lookAt.z + distance * MMath::Cos(panAngle * DEGREES_TO_RADIANS) * MMath::Cos(tiltAngle * DEGREES_TO_RADIANS);
        target.y = lookAt.y + distance * MMath::Sin(tiltAngle * DEGREES_TO_RADIANS);

        imposterCamera.SetPosition(target);
        imposterCamera.LookAt(lookAt);

        {
            float tx = static_cast<float>(j * tileSize);
```

### 3. 配对法线与颜色

第二次循环沿用相同的相机位置、视口与格子顺序，改用法线材质。颜色图和法线图的同一格必须来自同一个方向，否则轮廓和受光会错开。 [ImposterDemo.cpp · L310–355](ImposterDemo.cpp#L310-L355)

### 4. 找到当前格子

先让替身四边形朝向相机，再将观察方向投影到水平面求方位角，竖直分量决定俯仰。水平方向取余回绕，垂直方向限制在首末行。UV 乘单格比例再加格子起点。 [ImposterDemo.cpp · L469–501](ImposterDemo.cpp#L469-L501)

### 5. 恢复表面明暗

查出颜色与法线，把法线解码回有符号范围并计算受光。以颜色亮度是否大于零生成覆盖值，图集空白区因此透明。纯黑的模型区域也可能被这种判据误判。 [imposter.frag · L17–23](../assets/shaders/58_Imposter/imposter.frag#L17-L23)

## 动手验证

围绕南瓜改变观察方向，检查图集切换处的轮廓和光照，尤其留意朝向跨越首尾列时的连续性。

**对照实验**　水平缓慢绕行一周。每列跨 22.5 度，每行对应 11.25 度。相机在同一格内移动时轮廓来自同一张图，跨列时会有离散变化，最后一列应能回到第一列。

**排查方法**　背面图出现在正面时检查方位角符号和模型初始朝向。图集边缘漏出邻格颜色时，核对缩放、偏移和纹理过滤范围。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 58_Imposter
.\build\examples\Release\58_Imposter.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 58 --frames 12
```

## 关联文件

- [主程序](ImposterDemo.cpp)
- [早期版本的操作动画](../../preview/58_Imposter.gif)
- [着色器 58_Imposter](../assets/shaders/58_Imposter/)
- [diffuse.vert](../assets/shaders/58_Imposter/diffuse.vert)、[imposter.vert](../assets/shaders/58_Imposter/imposter.vert)、[normal.vert](../assets/shaders/58_Imposter/normal.vert)、[diffuse.frag](../assets/shaders/58_Imposter/diffuse.frag)、[imposter.frag](../assets/shaders/58_Imposter/imposter.frag)、[normal.frag](../assets/shaders/58_Imposter/normal.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 58 --frames 12 --capture
```

检查 `build/validation/58_Imposter.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
