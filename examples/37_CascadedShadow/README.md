# 37 四级级联阴影

[全部示例](../README.md) · [上一例](../36_OmniShadow/README.md) · [下一例](../38_IndirectDraw/README.md)

将不同覆盖范围的阴影投影放入一张四分区图集。

![37 · 四级级联阴影 · Windows](../../preview/37_CascadedShadow.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![37 · 四级级联阴影 · Android](../../preview/37_CascadedShadow_Android.png)

</details>

## 工作原理

一张覆盖很大范围的阴影图分给近处物体的纹素有限。本例让四个级联从相机近面开始，逐步扩大覆盖范围。每级都占深度图集的四分之一，较小的近景范围因此获得更高的纹素密度。

## 实现步骤

### 1. 设置分区

初始四个远端比例为 15、20、25、40。每级 UV 缩放为 0.5，四个起点由 0 和 0.5 组合而成。分区控制空间覆盖，偏移控制图集里的落点。 [CascadedShadowDemo.cpp · L541–557](CascadedShadowDemo.cpp#L541-L557)

### 2. 生成各级视锥

对每一层计算 `near + 比例 × (far - near)`，提取该段视锥八角点并转到光源空间。各层起点相同，因此覆盖范围会嵌套。 [ShadowCascades.h · L409–429](../common/ShadowCascades.h#L409-L429)

### 3. 稳定正交投影

按视锥对角线估算覆盖边长，再除以半张图集的像素宽得到每纹素的世界尺寸。让范围对齐到纹素网格，结合场景包围盒求近远面，减轻相机轻移时的闪动。 [ShadowCascades.h · L434–458](../common/ShadowCascades.h#L434-L458)

### 4. 绘制四个象限

在同一个阴影目标内依次设置半宽半高的视口和裁剪区，逐级换入光源矩阵。配合右上角缩略图检查四次绘制是否落在不同区域。 [CascadedShadowDemo.cpp · L335–377](CascadedShadowDemo.cpp#L335-L377)

### 5. 优先使用最细一级

把光源空间位置映射到每层的局部坐标，从第 0 级起找第一个 XY 都落在单位方形内的级别。这里以投影覆盖范围判定，不依赖固定的屏幕距离分界线。 [SimpleShadow.frag · L35–44](../assets/shaders/37_CascadedShadow/SimpleShadow.frag#L35-L44)

```glsl
for (int index = 0; index < 4 && cascadeFound == 0; ++index)
{
    shadowMapTextureCoord  = inLightViewPos * lightMVP.cascadeScale[index];
    shadowMapTextureCoord += lightMVP.cascadeOffset[index];
    if (min(shadowMapTextureCoord.x, shadowMapTextureCoord.y) > 0.0 && max(shadowMapTextureCoord.x, shadowMapTextureCoord.y) < 1.0)
    {
        cascadeIndex = index;
        cascadeFound = 1;
    }
}
```

### 6. 采样图集

重新投影到选中的级联，做齐次除法和 Y 翻转。局部 UV 乘缩放再加象限偏移，最后才比较接收点与图集中存储的深度。 [SimpleShadow.frag · L46–63](../assets/shaders/37_CascadedShadow/SimpleShadow.frag#L46-L63)

## 动手验证

打开 Debug，并通过 Camera 切换观察视角。逐级改变 Level1 到 Level4，检查边界和图集占用。

**对照实验**　第 3 个象限的偏移为 (0, 0.5)，把局部中心 (0.5, 0.5) 映射到图集应得到 (0.25, 0.75)。打开 Debug，缓慢增大 Level1，比较近处覆盖和阴影精度的变化。

**排查方法**　整个级别错位时，核对写入图集的视口与读取时的偏移。移动相机时边缘抖动，则检查每纹素尺寸是否按半张图集计算。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 37_CascadedShadow
.\build\examples\Release\37_CascadedShadow.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 37 --frames 12
```

## 关联文件

- [主程序](CascadedShadowDemo.cpp)
- [早期版本的操作动画](../../preview/37_CascadedShadow.gif)
- [着色器 37_CascadedShadow](../assets/shaders/37_CascadedShadow/)
- [级联与视锥计算](../common/ShadowCascades.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 37 --frames 12 --capture
```

检查 `build/validation/37_CascadedShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Shadow`（0、1）、`Camera`（0 至 5）、`Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 37 --exercise --frames 36 --logs build/validation/options
```
