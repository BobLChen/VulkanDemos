# 55 直接光照下的物理材质

[全部示例](../README.md) · [上一例](../54_ThreadedRendering/README.md) · [下一例](../56_PBR_IBL/README.md)

用同一双鞋观察金属度、粗糙度和光照强度对高光的影响。

![55 · 直接光照下的物理材质 · Windows](../../preview/55_PBR_DirectLighting.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![55 · 直接光照下的物理材质 · Android](../../preview/55_PBR_DirectLighting_Android.png)

</details>

## 工作原理

直接光照的物理材质把入射光分成漫反射和微表面镜面反射。粗糙度决定朝向半角方向的微表面分布，金属度改变正视反射率与漫反射比例。皮靴的鞋面、鞋底和折痕让这两种参数的影响容易区分。

## 实现步骤

### 1. 装配材质资源

为模型准备底色、切线空间法线和 ORM 纹理。光源颜色和强度来自控件，观察方向由相机与当前片元的世界位置确定。保证它们使用同一坐标空间。 [PBRDirectLightingDemo.cpp · L144–207](PBRDirectLightingDemo.cpp#L144-L207)

### 2. 还原表面输入

将底色转换到线性空间，把法线贴图从零到一解码后乘切线基。读取 ORM 的红、绿、蓝三个分量，分别乘遮蔽、粗糙度和金属度控件值。滑块是贴图值的乘数。 [obj.frag · L110–126](../assets/shaders/55_PBR_DirectLighting/obj.frag#L110-L126)

### 3. 分配反射颜色

非金属取 0.04 作为正视反射率，金属端使用底色。按金属度在两者间插值，同时降低漫反射底色。这样金属的高光可以带有材质本身的颜色。 [obj.frag · L129–132](../assets/shaders/55_PBR_DirectLighting/obj.frag#L129-L132)

```glsl
vec3 F0 = vec3(0.04);
F0 = mix(F0, albedo, metallic);

albedo = albedo * (1 - metallic) * (1 - 0.04);
```

### 4. 计算微表面项

用半角向量计算菲涅耳项 F，用 GGX 描述法线分布 D，用 Smith 函数描述可见比例 G。三者相乘后除以几何分母，再与漫反射一起乘入射余弦、光色和强度。 [obj.frag · L134–146](../assets/shaders/55_PBR_DirectLighting/obj.frag#L134-L146)

### 5. 对照各通道

Debug 可分别检查底色、法线、遮蔽、金属度和粗糙度。完整结果还会经过色调映射与显示转换。比较材质参数时应锁定曝光，避免把曝光变化误认为高光变化。 [obj.frag · L149–180](../assets/shaders/55_PBR_DirectLighting/obj.frag#L149-L180)

## 动手验证

固定 LightColor，先调 Roughness 观察高光宽度，再调 Metallic 比较颜色。使用 Debug 检查材质通道。

**对照实验**　假设 ORM 的绿色为 0.8，Roughness 乘数为 0.5，送入光照的有效粗糙度就是 0.4。观察鞋尖亮斑，增大乘数后通常会变宽，峰值随之降低。

**排查方法**　金属度控件几乎无效时先看 ORM 蓝通道，乘数无法把零变成非零。高光方向跟随 UV 接缝突变时，检查法线贴图解码与副切线方向。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 55_PBR_DirectLighting
.\build\examples\Release\55_PBR_DirectLighting.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 55 --frames 12
```

## 关联文件

- [主程序](PBRDirectLightingDemo.cpp)
- [着色器 55_PBR_DirectLighting](../assets/shaders/55_PBR_DirectLighting/)
- [obj.vert](../assets/shaders/55_PBR_DirectLighting/obj.vert)、[obj.frag](../assets/shaders/55_PBR_DirectLighting/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 55 --frames 12 --capture
```

检查 `build/validation/55_PBR_DirectLighting.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 5）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 55 --exercise --frames 36 --logs build/validation/options
```
