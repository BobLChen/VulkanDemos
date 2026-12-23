# 57 径向散射光束

[全部示例](../README.md) · [上一例](../56_PBR_IBL/README.md) · [下一例](../58_Imposter/README.md)

从发光轮廓与遮挡关系生成向外扩散的光束。

![57 · 径向散射光束 · Windows](../../preview/57_GodRay.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![57 · 径向散射光束 · Android](../../preview/57_GodRay_Android.png)

*这张 Android 实拍图取自本轮改用场景深度判断光源遮挡之前。上方 Windows 图展示修正后的光束效果。*

</details>

## 工作原理

屏幕空间光束来自一张可见光源图。对每个像素沿指向光心的方向多次采样，把途中可见的亮区贡献按距离衰减并相加。南瓜挡住的区域没有贡献，开孔附近则会拉出明亮的放射线。

## 实现步骤

### 1. 保留场景遮挡

先把南瓜写到场景颜色和深度附件。深度图同时具有深度附件与采样用途，并在通道结束时保存，供后续光源绘制查询。 [GodRayDemo.cpp · L140–165](GodRayDemo.cpp#L140-L165)

### 2. 生成独立的光源图

光源材质不写场景深度，将之前的深度图作为 `sceneDepth` 绑定。单独绘制发光球体，结果只记录能够从相机看到的亮区。 [GodRayDemo.cpp · L228–241](GodRayDemo.cpp#L228-L241)

### 3. 判断光源可见性

用片元窗口坐标定位同一像素，直接读取场景深度。光源位于已有表面后方就丢弃，在开口处才留下白色。这样不需要依赖第二个通道未保存的深度内容。 [emissive.frag · L8–15](../assets/shaders/57_GodRay/emissive.frag#L8-L15)

```glsl
void main()
{
    // The color-only light pass reads the preserved scene depth at the same pixel.
    float depth = texelFetch(sceneDepth, ivec2(gl_FragCoord.xy), 0).r;
    if (gl_FragCoord.z >= depth) discard;
    outFragColor.xyz = vec3(1.0, 1.0, 1.0);
    outFragColor.w   = 1.0;
}
```

### 4. 沿半径取样

光心固定在屏幕中心。从当前 UV 到光心的向量乘 Density 后分成 30 步。每步向光心靠近，乘 Weight 和累计衰减值，再把衰减值乘 Decay 留给下一步。 [combine.frag · L26–41](../assets/shaders/57_GodRay/combine.frag#L26-L41)

### 5. 叠加暖色光束

将积分结果乘颜色和曝光，再对高亮做压缩并加回场景。高亮集中在眼睛和嘴部的开口，实体遮挡仍应清晰可辨。 [combine.frag · L43–49](../assets/shaders/57_GodRay/combine.frag#L43-L49)

## 动手验证

逐项改变 Density、Decay 和 Weight，观察南瓜眼睛周围光束的长度、亮度和衰减。

**对照实验**　把 Decay 固定为 0.9，比较第 1 与第 11 个采样的权重。后者约为前者的 0.349 倍。保持衰减不动增加 Density，观察光束伸展范围。

**排查方法**　如果整个光球穿透了南瓜，检查场景深度的保存操作和采样像素位置。光束中心偏移时，检查屏幕中心假设是否仍与当前相机和光源投影一致。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 57_GodRay
.\build\examples\Release\57_GodRay.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 57 --frames 12
```

## 关联文件

- [主程序](GodRayDemo.cpp)
- [着色器 57_GodRay](../assets/shaders/57_GodRay/)
- [combine.vert](../assets/shaders/57_GodRay/combine.vert)、[emissive.vert](../assets/shaders/57_GodRay/emissive.vert)、[obj.vert](../assets/shaders/57_GodRay/obj.vert)、[combine.frag](../assets/shaders/57_GodRay/combine.frag)、[emissive.frag](../assets/shaders/57_GodRay/emissive.frag)、[obj.frag](../assets/shaders/57_GodRay/obj.frag)

目录还保留历史文件 `godray.vert.spv`，仓库中没有对应的 GLSL 源文件。当前示例不加载该文件，重编着色器时也不依赖它。

## 单例验证

```powershell
python tools/validate_examples.py --only 57 --frames 12 --capture
```

检查 `build/validation/57_GodRay.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
