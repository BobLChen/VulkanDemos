# 44 计算着色器光线追踪

[全部示例](../README.md) · [上一例](../43_ComputeParticles/README.md) · [下一例](../45_ComputeFrustum/README.md)

使用普通计算管线从每个像素发射视线并写入结果图像。

![44 · 计算着色器光线追踪 · Windows](../../preview/44_ComputeRaytracing.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![44 · 计算着色器光线追踪 · Android](../../preview/44_ComputeRaytracing_Android.png)

[移动端计算着色器](../../Android/app/src/main/shaders/44_ComputeRaytracing/Raytracing.comp) 保留光线求交路径。

</details>

## 工作原理

从相机穿过每个像素中心发出射线，在计算着色器里寻找最近交点。命中后累加局部光照，再按材质决定下一段反射或折射方向。整个过程由普通计算管线完成，适合与 61 号的 CPU 循环和 62 号的硬件遍历对照。

## 实现步骤

### 1. 组织场景

读取房间网格并收集几何和材质数据。桌面端着色器遍历对象和三角形，Android 分支预建包围盒层次结构，用来跳过不可能相交的几何。两个分支的数据布局需要分别匹配。 [ComputeRaytracingDemo.cpp · L142–190](ComputeRaytracingDemo.cpp#L142-L190)

### 2. 生成主射线

从存储图像取得实际宽高，排除超出边界的调用。把像素中心映射到相机平面，再用逆观察矩阵把方向转换到世界空间。方向的齐次分量为 0，避免相机平移改变方向。 [Raytracing.comp · L242–262](../assets/shaders/44_ComputeRaytracing/Raytracing.comp#L242-L262)

### 3. 找到有效交点

由三角形边和射线求出交点参数。用两个重心分量及其和排除三角形外部，再沿正向射线筛选距离。保留最近的有效候选，供后面读取位置和法线。 [Raytracing.comp · L67–114](../assets/shaders/44_ComputeRaytracing/Raytracing.comp#L67-L114)

### 4. 分配光照贡献

把当前表面的照明乘剩余颜色权重加入结果。再用反射或折射颜色衰减剩余贡献，更新下一条射线。折射向量退化时走反射路径。桌面端用十轮上限约束循环。 [Raytracing.comp · L199–229](../assets/shaders/44_ComputeRaytracing/Raytracing.comp#L199-L229)

### 5. 写入可显示的图像

将本帧参数写给计算对象，按输出宽高分成 16×16 的组，提交计算。显示材质已经把同一目标绑定为漫反射纹理，随后即可在全屏图元上显示。 [ComputeRaytracingDemo.cpp · L328–336](ComputeRaytracingDemo.cpp#L328-L336)

```cpp
void SetupComputeCommand()
{
    m_ComputeCommand->Begin();

    m_ComputeProcessor->SetUniform("uboParam", &m_RaytracingParam, sizeof(RaytracingParamBlock));
    m_ComputeProcessor->BindDispatch(m_ComputeCommand->cmdBuffer, (m_ComputeTarget->width + 15) / 16, (m_ComputeTarget->height + 15) / 16, 1);

    m_ComputeCommand->Submit();
}
```

### 6. 核对手机遍历方式

按节点边界测试射线，未命中时跳过一段记录，叶节点才查询具体三角形。比较两个平台时应对照材质和遮挡关系，不能拿两种存储格式逐字节比较。 [Raytracing.comp · L118–153](../../Android/app/src/main/shaders/44_ComputeRaytracing/Raytracing.comp#L118-L153)

## 动手验证

观察房间内物体、镜面和光源的关系。改变相机方向，检查画面边缘是否仍有连续像素。

**对照实验**　选择一个能在地面看到彩色物体倒影的视角。临时把桌面反弹上限减到 1，局部着色仍可见，多次反射的贡献会消失。恢复上限后观察倒影颜色。

**排查方法**　倒影偏移时检查反射方向和新射线起点。模型穿透时核对最近距离更新条件。仅一侧平台异常时先确认该平台加载了与几何数据配套的计算着色器。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 44_ComputeRaytracing
.\build\examples\Release\44_ComputeRaytracing.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 44 --frames 12
```

## 关联文件

- [主程序](ComputeRaytracingDemo.cpp)
- [着色器 44_ComputeRaytracing](../assets/shaders/44_ComputeRaytracing/)
- [Raytracing.comp](../assets/shaders/44_ComputeRaytracing/Raytracing.comp)、[Texture.vert](../assets/shaders/44_ComputeRaytracing/Texture.vert)、[Texture.frag](../assets/shaders/44_ComputeRaytracing/Texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 44 --frames 12 --capture
```

检查 `build/validation/44_ComputeRaytracing.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
