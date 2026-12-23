# 56 基于图像的环境光照

[全部示例](../README.md) · [上一例](../55_PBR_DirectLighting/README.md) · [下一例](../57_GodRay/README.md)

在 55 号的材质上加入环境漫反射与粗糙镜面反射。

![56 · 基于图像的环境光照 · Windows](../../preview/56_PBR_IBL.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![56 · 基于图像的环境光照 · Android](../../preview/56_PBR_IBL_Android.png)

</details>

## 工作原理

直接光只从给定方向照来，环境光则来自整个球面。本例把环境积分拆成可预计算的三份数据，即漫反射辐照度立方图、按粗糙度预过滤的镜面立方图和二维 BRDF 查找表。运行时按法线、反射方向和视角组合它们。

## 实现步骤

### 1. 安排生成顺序

先加载六个方向的 HDR 图，再生成辐照度、BRDF 表和预过滤环境。预过滤完成后也把它交给背景材质，让鞋子与背景取自同一环境，并让背景保持柔和。 [PBRIBLDemo.cpp · L37–44](PBRIBLDemo.cpp#L37-L44)

### 2. 计算漫反射环境

为每个立方图方向准备低频结果，把原环境作为采样输入。每个表面方向接收的是法线上方许多入射方向共同提供的光，因此运行时只需沿 N 一次查表。 [PBRIBLDemo.cpp · L464–521](PBRIBLDemo.cpp#L464-L521)

### 3. 将粗糙度放进各级纹理

循环遍历 mip 和立方体各面。用 `mip / (级数 - 1)` 得到当前粗糙度。越粗糙的表面积分方向越分散，写入更小的层级，供后续反射采样。 [PBRIBLDemo.cpp · L363–393](PBRIBLDemo.cpp#L363-L393)

### 4. 保存视角相关系数

用双通道半精度目标生成 BRDF 积分表。表的两个输入是观察余弦和粗糙度，两个输出在运行时分别作为反射率的乘数和附加项。 [PBRIBLDemo.cpp · L632–689](PBRIBLDemo.cpp#L632-L689)

### 5. 合并环境贡献

沿反射方向查预过滤环境，按 `N·V` 和粗糙度查 BRDF 表，再沿法线查辐照度。用菲涅耳项划分镜面与漫反射，最后把受遮蔽调制的环境贡献加到直接光上。 [obj.frag · L175–185](../assets/shaders/56_PBR_IBL/obj.frag#L175-L185)

```glsl
float roughLod   = uboParam.envParam.y * roughness;
vec3 prefiltered = texture(envPrefiltered, R, roughLod).xyz;
vec2 envBrdf     = texture(envBRDFLut, vec2(max(dot(N, V), 0.0f), roughness)).xy;
vec3 irradiance  = texture(envIrradiance, N).xyz;

vec3 ambientKS   = FresnelSchlickRoughness(N, V, F0, roughness);
vec3 ambientKD   = (vec3(1.0f) - ambientKS) * (1.0 - metallic);
vec3 envSpecular = prefiltered * (ambientKS * envBrdf.x + envBrdf.y);
vec3 ambient     = (albedo * irradiance * ambientKD + envSpecular);

vec3 finalColor = Lo + ambient * occlusion;
```

## 动手验证

从低到高调整 Roughness，观察鞋面反射是否由清晰变得模糊。固定参数后调整 Exposure 比较背景与主体。

**对照实验**　与 55 号保持相似的皮革参数，将直接光强度降至 0。本例的鞋面仍应有环境反射。继续增大粗糙度，观察鞋头上的环境亮斑由集中转为分散。

**排查方法**　只在某个方向反射错误时，核对六面视图的朝向与复制层号。所有粗糙度都一样时，检查每个 mip 是否实际生成、采样是否使用了随粗糙度变化的级别。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 56_PBR_IBL
.\build\examples\Release\56_PBR_IBL.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 56 --frames 12
```

## 关联文件

- [主程序](PBRIBLDemo.cpp)
- [着色器 56_PBR_IBL](../assets/shaders/56_PBR_IBL/)

## 单例验证

```powershell
python tools/validate_examples.py --only 56 --frames 12 --capture
```

检查 `build/validation/56_PBR_IBL.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 5）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 56 --exercise --frames 36 --logs build/validation/options
```
