# 11 皮肤纹理和预积分光照

[全部示例](../README.md) · [上一例](../10_Pipelines/README.md) · [下一例](../12_PushConstants/README.md)

在头部模型上组合基础颜色、法线和预积分查找表。

![11 · 皮肤纹理和预积分光照 · Windows](../../preview/11_Texture.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![11 · 皮肤纹理和预积分光照 · Android](../../preview/11_Texture_Android.png)

</details>

## 工作原理

皮肤的不同颜色分量在明暗交界处过渡宽度不同。本例用高细节和模糊两种法线近似这种差异，再按光照角与曲率查表修正。贴图预存了一部分计算，运行时只需采样和组合。

## 实现步骤

### 1. 准备切线空间

载入头部的位置、UV、法线和切线，上传底色、法线与两张查找表。沿着实际片元代码追踪，参与漫反射修正的是 `curvatureMap`。 [Texture.cpp · L154–171](Texture.cpp#L154-L171)

### 2. 解码两种法线

将切线、副切线和几何法线作为矩阵的三列。将法线贴图的 RGB 从零到一还原到负一到一，单位化后乘切线基。第二次采样额外使用 mip 偏移来软化细节。 [texture.frag · L66–76](../assets/shaders/11_Texture/texture.frag#L66-L76)

### 3. 取得曲率修正

把模糊法线与光方向的点积从有符号区间映射到横坐标。纵坐标由曲率经过缩放和偏置得到，查出的 RGB 分别修正三个通道。 [texture.frag · L28–34](../assets/shaders/11_Texture/texture.frag#L28-L34)

```glsl
vec3 EvaluateSSSDiffuseLight(vec3 normal, vec3 blurredNormal)
{
    float blurredNDL      = dot(blurredNormal, normalize(params.lightDir));
    float curvatureScaled = params.curvature * params.curvatureScaleBias.x + params.curvatureScaleBias.y;
    vec2 curvatureUV      = vec2(blurredNDL * 0.5 + 0.5, curvatureScaled);
    vec3 curvatureRGB     = texture(curvatureMap, curvatureUV).rgb * 0.5 - 0.25;
    vec3 normalFactor     = vec3(clamp(1.0 - blurredNDL, 0.0, 1.0));
```

### 4. 组合漫反射

背光侧提高模糊法线的比重。红通道直接用模糊结果，绿、蓝通道按不同权重混合法线。修正值相加后限制在可用范围，再乘光色。 [texture.frag · L36–45](../assets/shaders/11_Texture/texture.frag#L36-L45)

### 5. 从线性颜色到屏幕

将底色解码到线性空间，乘漫反射和环境光，再加轮廓项。最后由曝光控制色调映射，避免亮区直接被截成一片白。 [texture.frag · L78–86](../assets/shaders/11_Texture/texture.frag#L78-L86)

## 动手验证

转动 LightDirection，比较耳廓、鼻翼和脸颊的过渡。保持灯光不动，再调 Curvature 和 Exposure。

**对照实验**　固定相机和曝光，让光线从脸侧照来。先只改变模糊级别，比较脸颊纹理，再只改曲率，观察鼻翼明暗交界处的颜色过渡。

**排查方法**　凹凸方向反了先检查切线基方向和法线解码。若调曲率完全无效，检查曲率查表坐标是否越界后一直落在同一条边上。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 11_Texture
.\build\examples\Release\11_Texture.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 11 --frames 12
```

## 关联文件

- [主程序](Texture.cpp)
- [着色器 11_Texture](../assets/shaders/11_Texture/)
- [texture.vert](../assets/shaders/11_Texture/texture.vert)、[texture.frag](../assets/shaders/11_Texture/texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 11 --frames 12 --capture
```

检查 `build/validation/11_Texture.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
